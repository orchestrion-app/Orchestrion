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

#include "OrchestrionShell/IPerformanceChoice.h"

namespace dgk
{
/** IPerformanceChoice, the pieces played as written kept in the settings. */
class PerformanceChoice : public IPerformanceChoice
{
public:
  /** Once the settings are there. */
  void init();

  void setPiece(std::optional<QString> pieceId, QString performer) override;
  QString performer() const override;
  bool played() const override;
  void toggle() override;
  muse::async::Notification changed() const override;

private:
  std::optional<QString> m_pieceId;
  QString m_performer;
  muse::async::Notification m_changed;
};
} // namespace dgk
