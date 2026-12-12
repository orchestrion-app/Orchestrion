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
#include "RecordingComparisonModel.h"

#include <global/translation.h>

#include <cmath>

namespace dgk
{
RecordingComparisonModel::RecordingComparisonModel(QObject *parent)
    : QObject(parent)
{
  recordingComparison()->changed().onNotify(this,
                                            [this]
                                            {
                                              m_failure.clear();
                                              emit changed();
                                            });
  recordingComparison()->downloadProgressChanged().onNotify(
      this, [this] { emit changed(); });
  recordingComparison()->failed().onReceive(this,
                                            [this](const QString &message)
                                            {
                                              m_failure = message;
                                              emit changed();
                                            });
  performanceChoice()->changed().onNotify(this, [this] { emit changed(); });
}

RecordingComparisonModel::~RecordingComparisonModel()
{
  // Only while the window is open.
  recordingComparison()->setSwitchedOn(false);
}

bool RecordingComparisonModel::available() const
{
  return recordingComparison()->available();
}

bool RecordingComparisonModel::switchedOn() const
{
  return recordingComparison()->switchedOn();
}

void RecordingComparisonModel::setSwitchedOn(bool on)
{
  recordingComparison()->setSwitchedOn(on);
}

int RecordingComparisonModel::hearing() const
{
  return static_cast<int>(recordingComparison()->hearing());
}

void RecordingComparisonModel::setHearing(int hearing)
{
  if (hearing >= 0 && hearing <= 2)
    recordingComparison()->setHearing(
        static_cast<IRecordingComparison::Hearing>(hearing));
}

bool RecordingComparisonModel::splitEars() const
{
  return recordingComparison()->splitEars();
}

void RecordingComparisonModel::setSplitEars(bool split)
{
  recordingComparison()->setSplitEars(split);
}

QString RecordingComparisonModel::performer() const
{
  return performanceChoice()->performer();
}

QString RecordingComparisonModel::status() const
{
  const auto comparison = recordingComparison();
  if (!m_failure.isEmpty())
    return m_failure;
  if (!comparison->available())
    return muse::qtrc("orchestrion/comparison",
                      "This score has no recording to compare with. A piece "
                      "played as performed has one (View menu), if its "
                      "recording's address is known.");
  switch (comparison->state())
  {
  case IRecordingComparison::State::downloading:
    return comparison->downloadProgress() >= 0.0
               ? muse::qtrc("orchestrion/comparison",
                            "Downloading the recording… %1 %")
                     .arg(std::lround(comparison->downloadProgress() * 100))
               : muse::qtrc("orchestrion/comparison",
                            "Downloading the recording…");
  case IRecordingComparison::State::preparing:
    return muse::qtrc("orchestrion/comparison", "Preparing the recording…");
  case IRecordingComparison::State::comparing:
    return muse::qtrc("orchestrion/comparison",
                      "Playing. Stop, rewind, or click the score to move.");
  case IRecordingComparison::State::idle:
    break;
  }
  return comparison->switchedOn()
             ? muse::qtrc("orchestrion/comparison",
                          "Play compares from where the score is.")
             : muse::qtrc("orchestrion/comparison",
                          "Check the box, then play.");
}
} // namespace dgk
