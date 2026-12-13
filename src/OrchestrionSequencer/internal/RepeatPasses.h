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

#include "OrchestrionSequencer/RecordingTimeline.h"

#include <optional>
#include <vector>

namespace dgk
{
/**
 * Where a position of the score as written is played: several times, if in
 * a repeat. Positions are in ticks, with repeats where not said written.
 */
class RepeatPasses
{
public:
  RepeatPasses() = default;
  /** The score's bars, as played. */
  explicit RepeatPasses(const std::vector<RecordingBar> &bars);

  /** The first time `written` is played; none if it never is. */
  std::optional<int> First(int written) const;
  /**
   * The time meant by who clicks `written`, being at `now`: that of the pass
   * they are in, if it plays it; or else the last one before; or else the
   * next one.
   */
  std::optional<int> Nearby(int written, int now) const;
  /** The time after the one at `position`; after the last, the first. */
  std::optional<int> Next(int written, int position) const;
  /**
   * Where a loop from `loopIn` to `loopOut` (written), gone past at
   * `before`, starts over: the passes played since are all in the loop, so
   * that one around a whole repeat has both its passes, and one within it
   * stays in its pass.
   */
  std::optional<int> LoopStart(int loopIn, int loopOut, int before) const;

private:
  /** Bars played one after the other as they are written. */
  struct Stretch
  {
    int tick = 0;
    int writtenTick = 0;
    int length = 0;
    /** Where it plays `written`, if it does. */
    std::optional<int> Find(int written) const;
  };
  std::vector<Stretch> m_stretches;
};
} // namespace dgk
