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
#include "PerformanceChoice.h"

#include <global/settings.h>

#include <QStringList>

namespace dgk
{
namespace
{
/** The pieces played as written, by id, though they have a performance. */
const muse::Settings::Key PIECES_AS_WRITTEN("OrchestrionShell",
                                            "PIECES_AS_WRITTEN");

QStringList piecesAsWritten()
{
  return muse::settings()
      ->value(PIECES_AS_WRITTEN)
      .toQString()
      .split(',', Qt::SkipEmptyParts);
}
} // namespace

void PerformanceChoice::init()
{
  muse::settings()->setDefaultValue(PIECES_AS_WRITTEN, muse::Val{QString{}});
}

void PerformanceChoice::setPiece(std::optional<QString> pieceId,
                                 QString performer)
{
  if (pieceId == m_pieceId && performer == m_performer)
    return;
  m_pieceId = std::move(pieceId);
  m_performer = std::move(performer);
  m_changed.notify();
}

QString PerformanceChoice::performer() const { return m_performer; }

bool PerformanceChoice::played() const
{
  return !m_performer.isEmpty() &&
         !(m_pieceId && piecesAsWritten().contains(*m_pieceId));
}

void PerformanceChoice::toggle()
{
  if (!m_pieceId || m_performer.isEmpty())
    return;
  QStringList asWritten = piecesAsWritten();
  if (!asWritten.removeAll(*m_pieceId))
    asWritten << *m_pieceId;
  muse::settings()->setSharedValue(PIECES_AS_WRITTEN,
                                   muse::Val{asWritten.join(',')});
  m_changed.notify();
}

muse::async::Notification PerformanceChoice::changed() const
{
  return m_changed;
}
} // namespace dgk
