/*
 * This file is part of Orchestrion.
 *
 * Copyright (C) 2026 Matthieu Hodgkinson
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */
#include "PerformanceRecording.h"
#include "OrchestrionSequencer/IChord.h"

#include <global/translation.h>
#include <log.h>

#include <QAudioBuffer>
#include <QAudioDecoder>
#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSink>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QIODevice>
#include <QMediaDevices>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <algorithm>
#include <chrono>
#include <cmath>

namespace dgk
{
namespace
{
/** A download that has sent nothing for this long is given up. */
constexpr int stalledMs = 30000;
/** How often the player is told where the recording is. */
constexpr int clockIntervalMs = 50;
/** How long the recording plays before its first note, from the start. */
constexpr double kLeadInSeconds = 1.0;
/** What the sink holds: what is heard lags what it was handed by this. */
constexpr int sinkBufferMs = 100;

int16_t toInt16(float value)
{
  return static_cast<int16_t>(
      std::lround(std::clamp(value, -1.0f, 1.0f) * 32767.0f));
}
} // namespace

/**
 * The decoded recording, handed to the sink as it asks, as the hearing wants
 * it. The sink may read from a thread of its own.
 */
class RecordingSource : public QIODevice
{
public:
  explicit RecordingSource(std::shared_ptr<const std::vector<int16_t>> samples)
      : m_samples{std::move(samples)}
  {
  }

  void setHearing(IRecordingComparison::Hearing hearing, bool splitEars)
  {
    m_hearing = hearing;
    m_splitEars = splitEars;
  }
  void seekFrame(int64_t frame)
  {
    const std::lock_guard lock{m_mutex};
    m_frame = std::clamp<int64_t>(frame, 0, frames());
  }
  /** The next frame to be handed to the sink. */
  int64_t frame() const
  {
    const std::lock_guard lock{m_mutex};
    return m_frame;
  }
  bool ended() const { return frame() >= frames(); }

  bool isSequential() const override { return true; }
  qint64 bytesAvailable() const override
  {
    return (frames() - frame()) * 4 + QIODevice::bytesAvailable();
  }

protected:
  qint64 readData(char *data, qint64 maxSize) override
  {
    const std::lock_guard lock{m_mutex};
    const int64_t count = std::min<int64_t>(maxSize / 4, frames() - m_frame);
    const int16_t *in = m_samples->data() + 2 * m_frame;
    auto *out = reinterpret_cast<int16_t *>(data);
    switch (m_hearing.load())
    {
    case IRecordingComparison::Hearing::both:
      if (m_splitEars)
      {
        // The left ear, in mono
        for (int64_t i = 0; i < count; ++i)
        {
          out[2 * i] =
              toInt16(0.7f * (in[2 * i] + in[2 * i + 1]) / 32768.0f);
          out[2 * i + 1] = 0;
        }
        break;
      }
      [[fallthrough]];
    case IRecordingComparison::Hearing::recording:
      std::copy(in, in + 2 * count, out);
      break;
    case IRecordingComparison::Hearing::orchestrion:
      std::fill(out, out + 2 * count, int16_t{0});
      break;
    }
    m_frame += count;
    return count * 4;
  }
  qint64 writeData(const char *, qint64) override { return -1; }

private:
  int64_t frames() const
  {
    return static_cast<int64_t>(m_samples->size() / 2);
  }

  const std::shared_ptr<const std::vector<int16_t>> m_samples;
  mutable std::mutex m_mutex;
  int64_t m_frame = 0;
  std::atomic<IRecordingComparison::Hearing> m_hearing =
      IRecordingComparison::Hearing::recording;
  std::atomic<bool> m_splitEars = false;
};

PerformanceRecording::PerformanceRecording()
{
  m_clockTimer.setInterval(clockIntervalMs);
  connect(&m_clockTimer, &QTimer::timeout, this, [this] { tellClock(); });
}

PerformanceRecording::~PerformanceRecording()
{
  if (m_reply)
    m_reply->abort();
  if (m_sink)
    m_sink->stop();
}

void PerformanceRecording::setRecording(
    std::optional<QString> pieceId, QUrl url,
    std::shared_ptr<const RecordingTimeline> timeline)
{
  const bool availableBefore = available();
  if (pieceId != m_pieceId || url != m_url)
  {
    stop();
    m_pieceId = std::move(pieceId);
    m_url = std::move(url);
    m_samples.reset();
    m_decodedPath.clear();
  }
  m_timeline = std::move(timeline);
  if (!available())
    stop();
  else if (m_state == State::comparing)
    // Aligned anew (another sequencer, say): followed by the new timeline.
    orchestrion()->player()->FollowRecording(m_timeline);
  if (available() != availableBefore)
  {
    updatePlayDelegate();
    m_changed.notify();
  }
}

void PerformanceRecording::setSwitchedOn(bool on)
{
  if (on == m_switchedOn)
    return;
  m_switchedOn = on;
  if (!on)
    stop();
  updatePlayDelegate();
  m_changed.notify();
}

void PerformanceRecording::updatePlayDelegate()
{
  if (m_switchedOn && available())
    orchestrion()->player()->SetPlayDelegate([this] { start(); });
  else
    orchestrion()->player()->SetPlayDelegate(nullptr);
}

bool PerformanceRecording::available() const
{
  return m_pieceId && m_url.isValid() && !m_url.isEmpty() && m_timeline;
}

QString PerformanceRecording::cachePath() const
{
  const QString suffix = QFileInfo{m_url.path()}.suffix();
  return globalConfiguration()->userAppDataPath().toQString() +
         "/performances/recordings/" + m_pieceId.value_or(QString{}) +
         (suffix.isEmpty() ? QString{} : '.' + suffix);
}

void PerformanceRecording::start()
{
  if (!available() || m_state != State::idle)
    return;
  if (m_samples && m_decodedPath == cachePath())
    play();
  else if (QFileInfo{cachePath()}.size() > 0)
    decode();
  else
    download();
}

void PerformanceRecording::download()
{
  QDir{}.mkpath(QFileInfo{cachePath()}.absolutePath());
  m_file = std::make_unique<QSaveFile>(cachePath());
  if (!m_file->open(QIODevice::WriteOnly))
  {
    LOGW() << "Can't write " << cachePath();
    m_file.reset();
    fail(muse::qtrc("orchestrion", "The recording couldn't be saved."));
    return;
  }
  if (!m_network)
    m_network = std::make_unique<QNetworkAccessManager>();
  QNetworkRequest request{m_url};
  request.setHeader(QNetworkRequest::UserAgentHeader,
                    QCoreApplication::applicationName() + '/' +
                        QCoreApplication::applicationVersion());
  request.setTransferTimeout(stalledMs);
  m_reply = m_network->get(request);
  m_progress = -1.0;
  m_progressChanged.notify();
  setState(State::downloading);
  connect(m_reply, &QNetworkReply::readyRead, this,
          [this]
          {
            if (m_file)
              m_file->write(m_reply->readAll());
          });
  connect(m_reply, &QNetworkReply::downloadProgress, this,
          [this](qint64 received, qint64 total)
          {
            m_progress = total > 0 ? double(received) / double(total) : -1.0;
            m_progressChanged.notify();
          });
  connect(m_reply, &QNetworkReply::finished, this,
          [this, reply = m_reply]
          {
            reply->deleteLater();
            if (reply != m_reply)
              return; // Given up on.
            m_reply = nullptr;
            const bool ok = reply->error() == QNetworkReply::NoError;
            if (ok && m_file)
              m_file->write(reply->readAll());
            const bool saved = ok && m_file && m_file->commit();
            m_file.reset();
            setState(State::idle);
            if (!saved)
            {
              LOGW() << "Couldn't download " << m_url.toString() << ": "
                     << reply->errorString();
              fail(muse::qtrc("orchestrion",
                              "The recording couldn't be downloaded."));
              return;
            }
            decode();
          });
}

void PerformanceRecording::decode()
{
  auto samples = std::make_shared<std::vector<int16_t>>();
  m_sampleRate = 0;
  m_decoder = std::make_unique<QAudioDecoder>();
  QAudioDecoder *const decoder = m_decoder.get();
  QAudioFormat format;
  format.setSampleFormat(QAudioFormat::Int16);
  format.setChannelCount(2);
  const int deviceRate =
      QMediaDevices::defaultAudioOutput().preferredFormat().sampleRate();
  format.setSampleRate(deviceRate > 0 ? deviceRate : 48000);
  decoder->setAudioFormat(format);
  decoder->setSource(QUrl::fromLocalFile(cachePath()));
  LOGI() << "Decoding " << cachePath() << " at " << format.sampleRate()
         << " Hz";
  // Each handler only for the decoder that is still wanted.
  connect(decoder, &QAudioDecoder::bufferReady, this,
          [this, decoder, samples]
          {
            if (decoder != m_decoder.get())
              return;
            while (decoder->bufferAvailable())
            {
              const QAudioBuffer buffer = decoder->read();
              const QAudioFormat format = buffer.format();
              if (!format.isValid() || format.channelCount() < 1)
                continue;
              if (m_sampleRate == 0)
                m_sampleRate = format.sampleRate();
              const auto frames = static_cast<size_t>(buffer.frameCount());
              const size_t at = samples->size();
              samples->resize(at + 2 * frames);
              int16_t *const out = samples->data() + at;
              if (format.sampleFormat() == QAudioFormat::Int16 &&
                  format.channelCount() == 2)
              {
                std::copy_n(buffer.constData<int16_t>(), 2 * frames, out);
                continue;
              }
              const int channels = format.channelCount();
              const auto *const data = buffer.constData<char>();
              const int frameBytes = format.bytesPerFrame();
              const int sampleBytes = format.bytesPerSample();
              for (size_t i = 0; i < frames; ++i)
              {
                const char *const frame = data + i * frameBytes;
                const float left = format.normalizedSampleValue(frame);
                const float right =
                    channels > 1
                        ? format.normalizedSampleValue(frame + sampleBytes)
                        : left;
                out[2 * i] = toInt16(left);
                out[2 * i + 1] = toInt16(right);
              }
            }
          });
  connect(decoder, &QAudioDecoder::finished, this,
          [this, decoder, samples]
          {
            if (decoder != m_decoder.get())
              return;
            m_decoder.release()->deleteLater();
            LOGI() << "Decoded " << samples->size() / 2 << " frames at "
                   << m_sampleRate << " Hz";
            setState(State::idle);
            if (samples->empty() || m_sampleRate <= 0)
            {
              fail(muse::qtrc("orchestrion",
                              "The recording couldn't be played."));
              return;
            }
            m_samples = samples;
            m_decodedPath = cachePath();
            play();
          });
  connect(decoder, qOverload<QAudioDecoder::Error>(&QAudioDecoder::error),
          this,
          [this, decoder](QAudioDecoder::Error)
          {
            if (decoder != m_decoder.get())
              return;
            LOGW() << "Can't decode " << cachePath() << ": "
                   << decoder->errorString();
            m_decoder.release()->deleteLater();
            setState(State::idle);
            fail(muse::qtrc("orchestrion", "The recording couldn't be played."));
          });
  setState(State::preparing);
  decoder->start();
}

std::optional<int> PerformanceRecording::scoreTick() const
{
  const IOrchestrionSequencerPtr sequencer = orchestrion()->sequencer();
  if (!sequencer)
    return std::nullopt;
  std::optional<int> tick;
  for (const TrackIndex &voice : sequencer->GetAllVoices())
    if (const IChord *chord = sequencer->GetNextChord(voice))
    {
      const int begin = chord->GetBeginTick().withRepeats;
      tick = std::min(tick.value_or(begin), begin);
    }
  return tick;
}

void PerformanceRecording::play()
{
  if (!available() || !m_samples)
    return;
  // From where the score is; from its start, a little before the first
  // note, not after whatever the recording has before it.
  const double firstNote = m_timeline->Beats().front().seconds;
  double startSeconds = std::max(0.0, firstNote - kLeadInSeconds);
  const auto tick = scoreTick();
  if (tick && *tick > m_timeline->Beats().front().tick)
    startSeconds = m_timeline->SecondsAt(*tick).value_or(startSeconds);

  m_source = std::make_unique<RecordingSource>(m_samples);
  m_source->setHearing(m_hearing, m_splitEars);
  m_source->seekFrame(static_cast<int64_t>(startSeconds * m_sampleRate));
  m_source->open(QIODevice::ReadOnly);

  QAudioFormat format;
  format.setSampleFormat(QAudioFormat::Int16);
  format.setChannelCount(2);
  format.setSampleRate(m_sampleRate);
  m_sink = std::make_unique<QAudioSink>(QMediaDevices::defaultAudioOutput(),
                                        format);
  m_sink->setBufferSize(m_sampleRate * 4 * sinkBufferMs / 1000);
  connect(m_sink.get(), &QAudioSink::stateChanged, this,
          [this](QAudio::State state)
          {
            if (!m_sink || m_state != State::comparing)
              return;
            if (state == QAudio::IdleState && m_source && m_source->ended())
              // Played to its end.
              QTimer::singleShot(0, this, [this] { stop(); });
            else if (state == QAudio::StoppedState &&
                     m_sink->error() != QAudio::NoError)
            {
              LOGW() << "The recording's output failed: " << m_sink->error();
              QTimer::singleShot(
                  0, this,
                  [this]
                  {
                    stop();
                    fail(muse::qtrc("orchestrion",
                                    "The recording couldn't be played."));
                  });
            }
          });

  setState(State::comparing);
  applyHearing(true);
  orchestrion()->player()->FollowRecording(m_timeline);
  m_sink->start(m_source.get());
  m_clockTimer.start();
  tellClock();
}

void PerformanceRecording::stop()
{
  if (m_reply)
  {
    QNetworkReply *const reply = m_reply;
    m_reply = nullptr;
    reply->abort();
    if (m_file)
      m_file->cancelWriting();
    m_file.reset();
  }
  // Out of m_decoder first: stopping it may say it finished, at once.
  if (QAudioDecoder *const decoder = m_decoder.release())
  {
    decoder->disconnect(this);
    decoder->stop();
    decoder->deleteLater();
  }
  m_clockTimer.stop();
  if (m_sink)
  {
    m_sink->stop();
    m_sink.reset();
  }
  m_source.reset();
  const bool wasComparing = m_state == State::comparing;
  setState(State::idle);
  if (wasComparing)
  {
    applyHearing(false);
    // Nothing to follow any more, and the recording paused: else the next
    // play's following would still count as stopped by the user (the stop
    // button), and the score be held where the recording last was.
    const IOrchestrionPlayerPtr player = orchestrion()->player();
    player->FollowRecording(nullptr);
    player->SetRecordingClock(0.0, std::chrono::steady_clock::now(), 1.0,
                              false);
  }
}

void PerformanceRecording::seek(double seconds)
{
  if (m_state != State::comparing || !m_source)
    return;
  m_source->seekFrame(
      static_cast<int64_t>(std::max(0.0, seconds) * m_sampleRate));
  tellClock();
}

void PerformanceRecording::setHearing(Hearing hearing)
{
  if (hearing == m_hearing)
    return;
  m_hearing = hearing;
  if (m_source)
    m_source->setHearing(m_hearing, m_splitEars);
  applyHearing(m_state == State::comparing);
  m_changed.notify();
}

void PerformanceRecording::setSplitEars(bool split)
{
  if (split == m_splitEars)
    return;
  m_splitEars = split;
  if (m_source)
    m_source->setHearing(m_hearing, m_splitEars);
  applyHearing(m_state == State::comparing);
  m_changed.notify();
}

void PerformanceRecording::applyHearing(bool comparing)
{
  orchestrion()->player()->SetFollowingAudible(comparing &&
                                               m_hearing != Hearing::recording);
  if (const auto ear = synthesizerEar())
    ear->setRightEarOnly(comparing && m_hearing == Hearing::both &&
                         m_splitEars);
}

void PerformanceRecording::tellClock()
{
  if (m_state != State::comparing || !m_sink || !m_source)
    return;
  const qint64 buffered =
      std::max<qint64>(0, m_sink->bufferSize() - m_sink->bytesFree()) / 4;
  const double seconds =
      double(std::max<int64_t>(0, m_source->frame() - buffered)) /
      m_sampleRate;
  const bool playing = m_sink->state() == QAudio::ActiveState ||
                       m_sink->state() == QAudio::IdleState;
  orchestrion()->player()->SetRecordingClock(
      seconds, std::chrono::steady_clock::now(), 1.0, playing);
}

void PerformanceRecording::setState(State state)
{
  if (state == m_state)
    return;
  m_state = state;
  m_changed.notify();
}

void PerformanceRecording::fail(const QString &message)
{
  m_failed.send(message);
}
} // namespace dgk
