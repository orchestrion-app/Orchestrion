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
#include "project/iprojectsession.h"

#include <QObject>
#include <QString>

namespace dgk
{
/**
 * The Transpose window (File ▸ Transpose…): the whole open score transposed
 * by a named interval, after MuseScore's own transpose dialog — the
 * interval is one of engraving's Interval::allIntervals, in their order
 * (0 perfect unison … 25 perfect octave), up or down, with the key
 * signatures, the chord symbols and the double sharps/flats as options.
 */
class TransposeModel : public QObject,
                       public dgk::Injectable
{
  Q_OBJECT

  dgk::Inject<mu::project::IProjectSession> projectSession{this};
  dgk::Inject<IOrchestrion> orchestrion{this};

  /** Whether a score is open to transpose. */
  Q_PROPERTY(bool hasScore READ hasScore CONSTANT)
  /** Why the last transpose() failed; empty if it didn't. */
  Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
  explicit TransposeModel(QObject *parent = nullptr);

  bool hasScore() const;
  QString error() const;

  /**
   * Transposes the whole score by the interval `intervalIndex` names (the
   * order of engraving's Interval::allIntervals), up if `up` is true, down
   * otherwise. False, and an error, if it couldn't.
   */
  Q_INVOKABLE bool transpose(int intervalIndex, bool up, bool transposeKeys,
                             bool transposeChordNames,
                             bool useDoubleSharpsFlats);

signals:
  void errorChanged();

private:
  void setError(const QString &error);

  QString m_error;
};
} // namespace dgk
