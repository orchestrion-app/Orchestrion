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

#include <async/notification.h>
#include <modularity/imoduleinterface.h>

#include <QString>
#include <optional>

namespace dgk
{
/**
 * Whether the open piece is played as its performance was (a recording,
 * transcribed: see IOrchestrionSequencer::PlayPerformance) or as written:
 * the performer's choice, per piece, as performed until they choose.
 */
class IPerformanceChoice : MODULE_GLOBAL_EXPORT_INTERFACE
{
  INTERFACE_ID(IPerformanceChoice);

public:
  virtual ~IPerformanceChoice() = default;

  /**
   * The piece open, by id (none: not one of Rolls'), and who played its
   * performance (empty: it has none).
   */
  virtual void setPiece(std::optional<QString> pieceId, QString performer) = 0;
  /** Who played the open piece's performance; empty if it has none. */
  virtual QString performer() const = 0;
  /** Whether it is played as performed. */
  virtual bool played() const = 0;
  /** As performed, or as written: the other. */
  virtual void toggle() = 0;
  /** The piece, its performer or the choice changed. */
  virtual muse::async::Notification changed() const = 0;
};
} // namespace dgk
