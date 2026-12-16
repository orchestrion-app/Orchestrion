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
#include "GoToModel.h"

#include "OrchestrionSequencer/GoToRequest.h"
#include "OrchestrionSequencer/RecordingTimeline.h"
#include "OrchestrionShell/internal/RecordingSync.h"

#include <engraving/dom/jump.h>
#include <engraving/dom/keysig.h>
#include <engraving/dom/marker.h>
#include <engraving/dom/masterscore.h>
#include <engraving/dom/measure.h>
#include <engraving/dom/rehearsalmark.h>
#include <engraving/dom/segment.h>
#include <engraving/dom/spanner.h>
#include <engraving/dom/tempotext.h>
#include <engraving/dom/timesig.h>
#include <engraving/dom/volta.h>
#include <global/translation.h>
#include <notation/imasternotation.h>
#include <project/inotationproject.h>

#include <QClipboard>
#include <QGuiApplication>
#include <QStringList>
#include <QVariantMap>
#include <cmath>
#include <map>
#include <set>

namespace dgk
{
namespace
{
namespace me = mu::engraving;

constexpr int kQuarterTicks = me::Constants::DIVISION;

const me::MasterScore *ScoreOf(const mu::project::INotationProjectPtr &project)
{
  return project && project->masterNotation()
             ? project->masterNotation()->masterScore()
             : nullptr;
}

QString KeyName(const me::KeySigEvent &key)
{
  static const char *const majors[] = {"C♭", "G♭", "D♭", "A♭", "E♭",
                                       "B♭", "F",  "C",  "G",  "D",
                                       "A",  "E",  "B",  "F♯", "C♯"};
  static const char *const minors[] = {"A♭", "E♭", "B♭", "F",  "C",
                                       "G",  "D",  "A",  "E",  "B",
                                       "F♯", "C♯", "G♯", "D♯", "A♯"};
  const int index = static_cast<int>(key.key()) + 7;
  if (index < 0 || index >= 15)
    return {};
  return key.mode() == me::KeyMode::MINOR
             ? muse::qtrc("orchestrion", "%1 minor").arg(minors[index])
             : muse::qtrc("orchestrion", "%1 major").arg(majors[index]);
}

QString MarkerName(const me::Marker &marker)
{
  switch (marker.markerType())
  {
  case me::MarkerType::SEGNO:
  case me::MarkerType::VARSEGNO:
    return muse::qtrc("orchestrion", "Segno");
  case me::MarkerType::CODA:
  case me::MarkerType::VARCODA:
  case me::MarkerType::CODETTA:
    return muse::qtrc("orchestrion", "Coda");
  case me::MarkerType::FINE:
    return muse::qtrc("orchestrion", "Fine");
  case me::MarkerType::TOCODA:
  case me::MarkerType::TOCODASYM:
  case me::MarkerType::DA_CODA:
  case me::MarkerType::DA_DBLCODA:
    return muse::qtrc("orchestrion", "To Coda");
  case me::MarkerType::USER:
    break;
  }
  return marker.plainText().toQString();
}
} // namespace

GoToModel::GoToModel(QObject *parent) : QObject(parent)
{
  projectSession()->projectChanged().onNotify(this,
                                              [this] { updateLandmarks(); });
  updateLandmarks();
}

QVariantList GoToModel::landmarks() const { return m_landmarks; }

QString GoToModel::error() const { return m_error; }

void GoToModel::clearError() { setError({}); }

void GoToModel::setError(const QString &error)
{
  if (error == m_error)
    return;
  m_error = error;
  emit errorChanged();
}

bool GoToModel::go(const QString &text)
{
  const IOrchestrionSequencerPtr sequencer = orchestrion()->sequencer();
  const me::MasterScore *const score = ScoreOf(projectSession()->project());
  if (!sequencer || !score)
  {
    setError(muse::qtrc("orchestrion", "No score is open"));
    return false;
  }
  // Copied note information, pasted: the field keeps one line of it.
  QString said = text;
  if (const QClipboard *clipboard = QGuiApplication::clipboard())
  {
    const QString copied = clipboard->text();
    if (copied.contains('\n') && !text.trimmed().isEmpty() &&
        copied.simplified().startsWith(text.simplified()))
      said = copied;
  }
  const auto request = ParseGoTo(said.toStdString());
  if (!request)
  {
    setError(muse::qtrc("orchestrion",
                        "Type a bar (45), a beat (45 3.5), a pass of a "
                        "repeat (45/2) or a time in the recording (1:57)"));
    return false;
  }
  const std::vector<PlayedBar> bars = PlayedBars(*score);
  std::optional<Tick> target;
  if (const auto *bar = std::get_if<GoToBar>(&*request))
  {
    const int pass = bar->pass.value_or(1);
    const int offset =
        static_cast<int>(std::lround((bar->beat - 1.0) * kQuarterTicks));
    int passes = 0;
    // A pickup and the first whole bar may have the same number: the
    // beat in the one that has it.
    int left = offset;
    for (const PlayedBar &played : bars)
    {
      if (played.number != bar->bar)
        continue;
      passes = std::max(passes, played.pass);
      if (played.pass != pass)
        continue;
      if (left < played.length)
      {
        target = Tick{played.tick + left, played.writtenTick + left};
        break;
      }
      left -= played.length;
    }
    if (!target)
    {
      if (passes == 0)
        setError(muse::qtrc("orchestrion", "There is no bar %1")
                     .arg(bar->bar));
      else if (pass > passes)
        setError(muse::qtrc("orchestrion", "Bar %1 is played only %n time(s)",
                            nullptr, passes)
                     .arg(bar->bar));
      else
        setError(muse::qtrc("orchestrion", "Bar %1 has no beat %2")
                     .arg(bar->bar)
                     .arg(bar->beat));
      return false;
    }
  }
  else if (const auto *played = std::get_if<GoToPlayedTick>(&*request))
  {
    for (const PlayedBar &b : bars)
      if (played->tick >= b.tick && played->tick < b.tick + b.length)
      {
        target = Tick{played->tick, b.writtenTick + played->tick - b.tick};
        break;
      }
    if (!target)
    {
      setError(muse::qtrc("orchestrion", "The score has no tick %1")
                   .arg(played->tick));
      return false;
    }
  }
  else if (const auto *time = std::get_if<GoToRecordingTime>(&*request))
  {
    const auto timeline = sequencer->PerformanceTimeline();
    if (!timeline || timeline->Empty())
    {
      setError(muse::qtrc("orchestrion", "No performance is played"));
      return false;
    }
    // Before the recording's first beat, there.
    const RecordingBeat &first = timeline->Beats().front();
    const auto position = timeline->PositionAt(time->seconds);
    target = position ? Tick{position->tick, position->writtenTick}
                      : Tick{first.tick, first.writtenTick};
  }
  setError({});
  sequencer->GoToPosition(*target, JumpReason::GoTo);
  return true;
}

void GoToModel::goToLandmark(int tick)
{
  if (const IOrchestrionSequencerPtr sequencer = orchestrion()->sequencer())
    sequencer->GoToTick(tick, JumpReason::GoTo);
}

void GoToModel::updateLandmarks()
{
  // By tick, then in the order found: what each says there.
  std::map<int, QStringList> found;
  const auto add = [&](int tick, const QString &what)
  {
    QStringList &there = found[tick];
    if (!what.isEmpty() && !there.contains(what))
      there << what;
  };

  const me::MasterScore *const score = ScoreOf(projectSession()->project());
  std::map<int, const me::Measure *> measures;
  if (score)
  {
    std::optional<me::Key> lastKey;
    std::optional<me::Fraction> lastTime;
    for (const me::Measure *measure = score->firstMeasure(); measure;
         measure = measure->nextMeasure())
    {
      const int tick = measure->tick().ticks();
      measures[tick] = measure;
      if (measure->repeatStart())
        add(tick, muse::qtrc("orchestrion", "Repeat start"));
      for (const me::EngravingItem *item : measure->el())
        if (item->isMarker())
          add(tick, MarkerName(*me::toMarker(item)));
        else if (item->isJump())
          add(tick, me::toJump(item)->jumpTypeUserName().toQString());
      for (const me::Segment *segment = measure->first(); segment;
           segment = segment->next())
      {
        const int at = segment->tick().ticks();
        if (segment->isKeySigType())
          if (const auto *keySig = me::toKeySig(segment->element(0)))
          {
            const me::Key key = keySig->key();
            if (lastKey && key != *lastKey)
              add(at, muse::qtrc("orchestrion", "Key: %1")
                          .arg(KeyName(keySig->keySigEvent())));
            lastKey = key;
          }
        if (segment->isTimeSigType())
          if (const auto *timeSig = me::toTimeSig(segment->element(0)))
          {
            const me::Fraction sig = timeSig->sig();
            if (lastTime && !(sig == *lastTime))
              add(at, muse::qtrc("orchestrion", "Time: %1/%2")
                          .arg(sig.numerator())
                          .arg(sig.denominator()));
            lastTime = sig;
          }
        // What the page shows: not a tempo hidden for playback.
        for (const me::EngravingItem *annotation : segment->annotations())
          if (!annotation->visible())
            continue;
          else if (annotation->isTempoText())
            add(at, me::toTempoText(annotation)->plainText().toQString());
          else if (annotation->isRehearsalMark())
            add(at, muse::qtrc("orchestrion", "Rehearsal mark %1")
                        .arg(me::toRehearsalMark(annotation)
                                 ->plainText()
                                 .toQString()));
      }
      if (const me::Measure *next = measure->nextMeasure())
      {
        const me::BarLineType line = measure->endBarLineType();
        if (line == me::BarLineType::DOUBLE || line == me::BarLineType::END)
          add(next->tick().ticks(),
              muse::qtrc("orchestrion", "After a double bar line"));
      }
      else
        add(tick, muse::qtrc("orchestrion", "Last bar"));
    }
    for (const auto &[tick, spanner] : score->spannerMap().map())
      if (spanner->isVolta())
      {
        QStringList endings;
        for (const int ending : me::toVolta(spanner)->endings())
          endings << QString::number(ending);
        add(spanner->tick().ticks(),
            muse::qtrc("orchestrion", "Ending %1").arg(endings.join(", ")));
      }
  }

  m_landmarks.clear();
  for (const auto &[tick, what] : found)
  {
    if (what.isEmpty())
      continue;
    const auto measure = measures.upper_bound(tick);
    if (measure == measures.begin())
      continue;
    const me::Measure *const in = std::prev(measure)->second;
    const int number = in->measureNumber() + 1;
    const double beat =
        1.0 + double(tick - in->tick().ticks()) / kQuarterTicks;
    const QString where =
        tick == in->tick().ticks()
            ? muse::qtrc("orchestrion", "Bar %1").arg(number)
            : muse::qtrc("orchestrion", "Bar %1, beat %2")
                  .arg(number)
                  .arg(beat, 0, 'g', 4);
    QVariantMap landmark;
    landmark["label"] = where + " · " + what.join(" · ");
    landmark["tick"] = tick;
    m_landmarks << landmark;
  }
  emit landmarksChanged();
}
} // namespace dgk
