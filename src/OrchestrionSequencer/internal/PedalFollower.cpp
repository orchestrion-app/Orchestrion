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
#include "PedalFollower.h"

#include <algorithm>

namespace dgk
{
PedalFollower::PedalFollower(std::vector<PerformedScore::PedalAt> pedal)
    : m_pedal{std::move(pedal)}
{
}

void PedalFollower::Reset()
{
  m_strike.reset();
  m_next = 0;
  m_waiting = false;
}

PedalFollower::Action PedalFollower::OnStrike(int tick, double nowMs,
                                              double ticksPerMs)
{
  // The other hand's half of a chord, or a hand lagging the other, changes
  // nothing.
  if (m_strike && tick <= m_strike->tick)
    return Action::none;
  const auto next = static_cast<size_t>(
      std::upper_bound(m_pedal.begin(), m_pedal.end(), tick,
                       [](int tick, const PerformedScore::PedalAt &change)
                       { return tick < change.tick; }) -
      m_pedal.begin());
  const bool wasDown = m_strike && m_next > 0 && m_pedal[m_next - 1].down;
  const bool down = next > 0 && m_pedal[next - 1].down;
  const bool lifted =
      wasDown && std::any_of(m_pedal.begin() + m_next, m_pedal.begin() + next,
                             [](const PerformedScore::PedalAt &change)
                             { return !change.down; });
  m_strike = Strike{tick, nowMs, ticksPerMs};
  m_next = next;
  m_waiting = false;
  if (down)
    return !wasDown ? Action::press : lifted ? Action::change : Action::none;
  return wasDown ? Action::lift : Action::none;
}

std::optional<double> PedalFollower::NextMs() const
{
  if (!m_strike || m_waiting || m_next >= m_pedal.size() ||
      m_strike->ticksPerMs <= 0.0)
    return std::nullopt;
  return m_strike->ms +
         (m_pedal[m_next].tick - m_strike->tick) / m_strike->ticksPerMs;
}

PedalFollower::Action PedalFollower::OnDue(double nowMs,
                                           std::optional<int> nextChord)
{
  const auto due = NextMs();
  if (!due || *due > nowMs)
    return Action::none;
  const PerformedScore::PedalAt &change = m_pedal[m_next];
  if (nextChord && change.tick >= *nextChord)
  {
    m_waiting = true;
    return Action::none;
  }
  const bool wasDown = m_next > 0 && m_pedal[m_next - 1].down;
  ++m_next;
  if (change.down == wasDown)
    return Action::none;
  return change.down ? Action::press : Action::lift;
}
} // namespace dgk
