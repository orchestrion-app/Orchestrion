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
#include "TransposeModel.h"

#include <global/translation.h>
#include <notation/imasternotation.h>
#include <notation/inotation.h>
#include <notation/inotationinteraction.h>
#include <notation/notationtypes.h>

namespace dgk
{
TransposeModel::TransposeModel(QObject *parent)
    : QObject(parent)
{
}

bool TransposeModel::hasScore() const
{
  return projectSession()->masterNotation() != nullptr;
}

QString TransposeModel::error() const
{
  return m_error;
}

bool TransposeModel::transpose(int intervalIndex, bool up, bool transposeKeys,
                               bool transposeChordNames,
                               bool useDoubleSharpsFlats)
{
  const auto notation = projectSession()->masterNotation();
  if (!notation)
  {
    setError(muse::qtrc("orchestrion/transpose", "No score is open."));
    return false;
  }

  const auto interaction = notation->notation()->interaction();
  // MuseScore's transpose works on the selection: select the whole score
  // first — a range selection, which is what transposing the key signatures
  // needs — and clear it after, as MuseScore's own dialog does.
  interaction->select(mu::notation::SelectionTarget::All);

  mu::notation::TransposeOptions options;
  options.mode = mu::notation::TransposeMode::BY_INTERVAL;
  options.direction = up ? mu::notation::TransposeDirection::UP
                         : mu::notation::TransposeDirection::DOWN;
  options.key = mu::notation::Key::C;
  options.interval = intervalIndex;
  options.needTransposeKeys = transposeKeys;
  options.needTransposeChordNames = transposeChordNames;
  options.needTransposeDoubleSharpsFlats = useDoubleSharpsFlats;

  const bool ok = interaction->transpose(options);
  interaction->clearSelection();
  if (!ok)
  {
    setError(muse::qtrc("orchestrion/transpose",
                        "The score could not be transposed."));
    return false;
  }

  setError(QString());
  // The sequencer was built on the score's old notes: rebuild it on the new
  // ones, resuming where the player was. A perfect unison changes nothing.
  if (intervalIndex != 0)
    orchestrion()->scoreEdited();
  return true;
}

void TransposeModel::setError(const QString &error)
{
  if (m_error == error)
    return;
  m_error = error;
  emit errorChanged();
}
} // namespace dgk
