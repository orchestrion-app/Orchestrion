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
#include "OrchestrionShell/IPerformanceChoice.h"
#include "OrchestrionShell/IRecordingComparison.h"
#include "async/asyncable.h"

#include <QObject>
#include <QString>

namespace dgk
{
/**
 * The window comparing the performance with its recording
 * (IRecordingComparison): switched on while the box is checked, and off when
 * the window closes; what is heard; how it is going.
 */
class RecordingComparisonModel : public QObject,
                                 public dgk::Injectable,
                                 public muse::async::Asyncable
{
  Q_OBJECT

  dgk::Inject<IRecordingComparison> recordingComparison{this};
  dgk::Inject<IPerformanceChoice> performanceChoice{this};

  Q_PROPERTY(bool available READ available NOTIFY changed)
  Q_PROPERTY(bool switchedOn READ switchedOn WRITE setSwitchedOn NOTIFY changed)
  /** 0: the recording, 1: Orchestrion, 2: both (IRecordingComparison). */
  Q_PROPERTY(int hearing READ hearing WRITE setHearing NOTIFY changed)
  /** Hearing both: one in each ear. */
  Q_PROPERTY(bool splitEars READ splitEars WRITE setSplitEars NOTIFY changed)
  /** Who played the recording; empty if not known. */
  Q_PROPERTY(QString performer READ performer NOTIFY changed)
  /** How it is going, or what to do, for the user. */
  Q_PROPERTY(QString status READ status NOTIFY changed)

public:
  explicit RecordingComparisonModel(QObject *parent = nullptr);
  ~RecordingComparisonModel() override;

  bool available() const;
  bool switchedOn() const;
  void setSwitchedOn(bool);
  int hearing() const;
  void setHearing(int);
  bool splitEars() const;
  void setSplitEars(bool);
  QString performer() const;
  QString status() const;

signals:
  void changed();

private:
  /** Why it last couldn't go on; until it changes state. */
  QString m_failure;
};
} // namespace dgk
