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
#include "internal/PedalFollower.h"

#include <gtest/gtest.h>

namespace dgk
{
namespace
{
using Action = PedalFollower::Action;

constexpr int quarter = 480;
/** A quarter every half second. */
constexpr double ticksPerMs = 0.96;

/** Down at the start, changed a little after each of the next quarters. */
std::vector<PerformedScore::PedalAt> Legato()
{
  return {{0, true},    {528, false},  {576, true},
          {1008, false}, {1056, true}, {1488, false}};
}
} // namespace

TEST(PedalFollowerTests, ChangesThePedalAfterTheStrikeAtThePerformersTempo)
{
  PedalFollower pedal{Legato()};
  EXPECT_FALSE(pedal.NextMs());
  EXPECT_EQ(pedal.OnStrike(0, 0.0, ticksPerMs), Action::press);
  EXPECT_EQ(pedal.OnStrike(quarter, 500.0, ticksPerMs), Action::none);
  EXPECT_DOUBLE_EQ(*pedal.NextMs(), 550.0);
  EXPECT_EQ(pedal.OnDue(549.0, 2 * quarter), Action::none);
  EXPECT_EQ(pedal.OnDue(550.0, 2 * quarter), Action::lift);
  EXPECT_DOUBLE_EQ(*pedal.NextMs(), 600.0);
  EXPECT_EQ(pedal.OnDue(600.0, 2 * quarter), Action::press);
  // Half as fast.
  EXPECT_EQ(pedal.OnStrike(2 * quarter, 1500.0, ticksPerMs / 2), Action::none);
  EXPECT_DOUBLE_EQ(*pedal.NextMs(), 1600.0);
}

TEST(PedalFollowerTests, WaitsForTheStrikeAChangeComesAfter)
{
  PedalFollower pedal{Legato()};
  pedal.OnStrike(0, 0.0, ticksPerMs);
  // The second quarter is late: the pedal holds until it is struck.
  EXPECT_EQ(pedal.OnDue(700.0, quarter), Action::none);
  EXPECT_FALSE(pedal.NextMs());
  EXPECT_EQ(pedal.OnStrike(quarter, 900.0, ticksPerMs), Action::none);
  EXPECT_DOUBLE_EQ(*pedal.NextMs(), 950.0);
}

TEST(PedalFollowerTests, AStrikeCatchesUp)
{
  PedalFollower pedal{Legato()};
  pedal.OnStrike(0, 0.0, ticksPerMs);
  // Past a lift and a press not made: the harmonies aren't to blur.
  EXPECT_EQ(pedal.OnStrike(2 * quarter, 100.0, ticksPerMs), Action::change);
  EXPECT_EQ(pedal.OnStrike(4 * quarter, 200.0, ticksPerMs), Action::lift);
  EXPECT_FALSE(pedal.NextMs());
}

TEST(PedalFollowerTests, TheOtherHandsStrikeChangesNothing)
{
  PedalFollower pedal{Legato()};
  pedal.OnStrike(0, 0.0, ticksPerMs);
  pedal.OnStrike(quarter, 500.0, ticksPerMs);
  EXPECT_EQ(pedal.OnStrike(quarter, 520.0, ticksPerMs), Action::none);
  EXPECT_EQ(pedal.OnStrike(0, 530.0, ticksPerMs), Action::none);
  EXPECT_DOUBLE_EQ(*pedal.NextMs(), 550.0);
}

TEST(PedalFollowerTests, StartsAnywhere)
{
  PedalFollower pedal{Legato()};
  // Between a lift and the press after it.
  EXPECT_EQ(pedal.OnStrike(550, 0.0, ticksPerMs), Action::none);
  pedal.Reset();
  EXPECT_FALSE(pedal.NextMs());
  EXPECT_EQ(pedal.OnStrike(2 * quarter, 0.0, ticksPerMs), Action::press);
  // Back to before, the pedal up.
  pedal.Reset();
  EXPECT_EQ(pedal.OnStrike(0, 1000.0, ticksPerMs), Action::press);
}
} // namespace dgk
