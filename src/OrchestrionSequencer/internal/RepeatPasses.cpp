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
#include "RepeatPasses.h"

namespace dgk
{
std::optional<int> RepeatPasses::Stretch::Find(int written) const
{
  if (written < writtenTick || written >= writtenTick + length)
    return std::nullopt;
  return tick + written - writtenTick;
}

RepeatPasses::RepeatPasses(const std::vector<RecordingBar> &bars)
{
  for (const RecordingBar &bar : bars)
  {
    if (!m_stretches.empty())
      if (Stretch &last = m_stretches.back();
          last.tick + last.length == bar.tick &&
          last.writtenTick + last.length == bar.writtenTick)
      {
        last.length += bar.length;
        continue;
      }
    m_stretches.push_back({bar.tick, bar.writtenTick, bar.length});
  }
}

std::optional<int> RepeatPasses::First(int written) const
{
  for (const Stretch &stretch : m_stretches)
    if (const auto tick = stretch.Find(written))
      return tick;
  return std::nullopt;
}

std::optional<int> RepeatPasses::Nearby(int written, int now) const
{
  std::optional<int> before;
  for (const Stretch &stretch : m_stretches)
  {
    const auto tick = stretch.Find(written);
    if (!tick)
      continue;
    if (now >= stretch.tick && now < stretch.tick + stretch.length)
      return tick;
    if (*tick <= now)
      before = tick;
    else
      return before ? before : tick;
  }
  return before;
}

std::optional<int> RepeatPasses::Next(int written, int position) const
{
  for (const Stretch &stretch : m_stretches)
    if (const auto tick = stretch.Find(written); tick && *tick > position)
      return tick;
  return First(written);
}

std::optional<int> RepeatPasses::LoopStart(int loopIn, int loopOut,
                                           int before) const
{
  std::optional<int> start;
  for (const Stretch &stretch : m_stretches)
  {
    if (stretch.tick >= before)
      break;
    if (const auto tick = stretch.Find(loopIn);
        tick && !start && *tick < before)
      start = tick;
    // Out of the loop on the way: it starts in a later pass.
    const int writtenEnd = stretch.writtenTick + stretch.length;
    if (writtenEnd > loopOut &&
        stretch.Find(loopOut).value_or(stretch.tick) < before)
      start.reset();
  }
  return start;
}
} // namespace dgk
