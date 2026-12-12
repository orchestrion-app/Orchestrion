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
#pragma once

#include "OrchestrionCommon/OrchestrionIoc.h"
#include "OrchestrionSequencer/IOrchestrion.h"
#include "OrchestrionShell/IRecordingComparison.h"
#include "OrchestrionSynthesis/ISynthesizerEar.h"
#include "async/asyncable.h"
#include "global/iglobalconfiguration.h"

#include <QObject>
#include <QTimer>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

class QAudioDecoder;
class QAudioSink;
class QNetworkAccessManager;
class QNetworkReply;
class QSaveFile;

namespace dgk
{
class RecordingSource;

/**
 * Downloads the recording, decodes it whole, and plays it through an audio
 * sink of its own, as the hearing wants it (the left ear only, in mono, for
 * both); tells the player where it is, as heard: what was handed to the sink
 * less what it still holds.
 */
class PerformanceRecording : public QObject,
                             public IRecordingComparison,
                             public dgk::Injectable,
                             public muse::async::Asyncable
{
  Q_OBJECT

  dgk::Inject<IOrchestrion> orchestrion{this};
  dgk::Inject<ISynthesizerEar> synthesizerEar{this};
  dgk::Inject<muse::IGlobalConfiguration> globalConfiguration{this};

public:
  PerformanceRecording();
  ~PerformanceRecording() override;

  void setRecording(std::optional<QString> pieceId, QUrl url,
                    std::shared_ptr<const RecordingTimeline> timeline) override;
  bool available() const override;
  State state() const override { return m_state; }
  double downloadProgress() const override { return m_progress; }
  bool switchedOn() const override { return m_switchedOn; }
  void setSwitchedOn(bool) override;
  void start() override;
  void stop() override;
  void seek(double seconds) override;
  Hearing hearing() const override { return m_hearing; }
  void setHearing(Hearing) override;
  bool splitEars() const override { return m_splitEars; }
  void setSplitEars(bool) override;
  muse::async::Notification changed() const override { return m_changed; }
  muse::async::Notification downloadProgressChanged() const override
  {
    return m_progressChanged;
  }
  muse::async::Channel<QString> failed() const override { return m_failed; }

private:
  QString cachePath() const;
  void download();
  void decode();
  void play();
  /** Tells the player where the recording is, as heard. */
  void tellClock();
  void setState(State);
  void fail(const QString &message);
  /** Where the score is: its voices' next chords, the earliest. */
  std::optional<int> scoreTick() const;
  /** Play to start the comparison, while it is on and possible. */
  void updatePlayDelegate();
  /** The player and the synthesizers as the hearing wants them. */
  void applyHearing(bool comparing);

  std::optional<QString> m_pieceId;
  QUrl m_url;
  std::shared_ptr<const RecordingTimeline> m_timeline;
  State m_state = State::idle;
  double m_progress = -1.0;
  Hearing m_hearing = Hearing::recording;
  bool m_switchedOn = false;
  bool m_splitEars = false;
  muse::async::Notification m_changed;
  muse::async::Notification m_progressChanged;
  muse::async::Channel<QString> m_failed;

  std::unique_ptr<QNetworkAccessManager> m_network;
  QNetworkReply *m_reply = nullptr;
  std::unique_ptr<QSaveFile> m_file;

  std::unique_ptr<QAudioDecoder> m_decoder;
  /** The recording decoded, stereo, interleaved, at m_sampleRate. */
  std::shared_ptr<std::vector<int16_t>> m_samples;
  /** Which file m_samples is. */
  QString m_decodedPath;
  int m_sampleRate = 0;

  std::unique_ptr<RecordingSource> m_source;
  std::unique_ptr<QAudioSink> m_sink;
  QTimer m_clockTimer;
};
} // namespace dgk
