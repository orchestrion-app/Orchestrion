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

#include "PerformancePlayback.h"

#include <optional>
#include <vector>

namespace dgk
{
/**
 * Pedals as a performance did, for a performer who plays the score at their
 * own pace. Pianists mostly change the pedal a little after a strike: so are
 * the changes made here, as long after the performer's strikes as their
 * tempo has it. A strike catches up with the changes due before it.
 *
 * Positions are in ticks with repeats, times in ms on the caller's clock.
 */
class PedalFollower
{
public:
  enum class Action
  {
    none,
    lift,
    press,
    /** Lift, for the dampers to act, then press. */
    change
  };

  /** `pedal`: the performance's changes, by tick. */
  explicit PedalFollower(std::vector<PerformedScore::PedalAt> pedal = {});

  /** Whether there is no pedalling to follow. */
  bool Empty() const { return m_pedal.empty(); }
  /** The performer is somewhere else, or has stopped; the pedal is up. */
  void Reset();
  /** What to do as the performer strikes the chord at `tick`. */
  Action OnStrike(int tick, double nowMs, double ticksPerMs);
  /** Where the performer struck last (the furthest). */
  std::optional<int> StrikeTick() const
  {
    return m_strike ? std::make_optional(m_strike->tick) : std::nullopt;
  }
  /** When the next change is due, if the performer is playing. */
  std::optional<double> NextMs() const;
  /**
   * What to do once NextMs has come. Not for a change at or after the
   * performer's next chord, at `nextChord`: it waits for its strike.
   */
  Action OnDue(double nowMs, std::optional<int> nextChord);

private:
  struct Strike
  {
    int tick = 0;
    double ms = 0.0;
    double ticksPerMs = 0.0;
  };

  std::vector<PerformedScore::PedalAt> m_pedal;
  /** The last one, the furthest in the score. */
  std::optional<Strike> m_strike;
  /** The first of the changes not made yet. */
  size_t m_next = 0;
  /** Whether that one waits for a strike. */
  bool m_waiting = false;
};
} // namespace dgk
