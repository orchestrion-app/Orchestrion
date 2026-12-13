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
#include <gtest/gtest.h>

#include "internal/RepeatPasses.h"

namespace dgk
{
namespace
{
constexpr int bar = 1920;

/** The bars in the order they are played, by their number as written. */
RepeatPasses Played(const std::vector<int> &writtenBars)
{
  std::vector<RecordingBar> bars;
  for (const int written : writtenBars)
    bars.push_back({static_cast<int>(bars.size()) * bar, written * bar, bar});
  return RepeatPasses{bars};
}
} // namespace

TEST(RepeatPassesTests, WithoutRepeatsIsAsWritten)
{
  const RepeatPasses passes = Played({0, 1, 2});
  EXPECT_EQ(passes.First(bar + 480), bar + 480);
  EXPECT_EQ(passes.Nearby(2 * bar, 0), 2 * bar);
  EXPECT_EQ(passes.Next(bar, bar), bar);
  EXPECT_EQ(passes.LoopStart(bar, 2 * bar, 2 * bar), bar);
  EXPECT_FALSE(passes.First(3 * bar));
  EXPECT_FALSE(RepeatPasses{}.Nearby(0, 0));
}

TEST(RepeatPassesTests, AClickStaysInThePass)
{
  // ‖: 0 1 2 :‖ 3 4
  const RepeatPasses passes = Played({0, 1, 2, 0, 1, 2, 3, 4});
  // In the first pass, back and forth
  EXPECT_EQ(passes.Nearby(0, 2 * bar), 0);
  EXPECT_EQ(passes.Nearby(2 * bar, 0), 2 * bar);
  // In the second
  EXPECT_EQ(passes.Nearby(bar + 480, 5 * bar), 4 * bar + 480);
  EXPECT_EQ(passes.Nearby(2 * bar, 3 * bar), 5 * bar);
  // After the repeat: where it is with repeats, and back into the second
  EXPECT_EQ(passes.Nearby(4 * bar, 6 * bar), 7 * bar);
  EXPECT_EQ(passes.Nearby(bar, 7 * bar), 4 * bar);
  // Past the end
  EXPECT_EQ(passes.Nearby(bar, 8 * bar), 4 * bar);
}

TEST(RepeatPassesTests, AClickBesideTheEndings)
{
  // ‖: 0 1 [1. 2] :‖ [2. 3] 4
  const RepeatPasses passes = Played({0, 1, 2, 0, 1, 3, 4});
  // From the second ending, back into the second pass
  EXPECT_EQ(passes.Nearby(bar, 5 * bar), 4 * bar);
  // The first ending, played before only
  EXPECT_EQ(passes.Nearby(2 * bar, 5 * bar), 2 * bar);
  // The second ending, from the first pass: yet to come
  EXPECT_EQ(passes.Nearby(3 * bar, bar), 5 * bar);
}

TEST(RepeatPassesTests, TheNextPassComesRound)
{
  const RepeatPasses passes = Played({0, 1, 0, 1, 2});
  EXPECT_EQ(passes.Next(bar, bar), 3 * bar);
  EXPECT_EQ(passes.Next(bar, 3 * bar), bar);
  EXPECT_EQ(passes.Next(2 * bar, 4 * bar), 4 * bar);
}

TEST(RepeatPassesTests, ALoopStartsOverInItsPass)
{
  // ‖: 0 1 2 :‖ 3
  const RepeatPasses passes = Played({0, 1, 2, 0, 1, 2, 3});
  // Within the repeat, in either pass
  EXPECT_EQ(passes.LoopStart(bar, 2 * bar, 2 * bar), bar);
  EXPECT_EQ(passes.LoopStart(bar, 2 * bar, 5 * bar), 4 * bar);
  // Around it: both passes
  EXPECT_EQ(passes.LoopStart(0, 3 * bar, 6 * bar), 0);
  // After it
  EXPECT_EQ(passes.LoopStart(3 * bar, 4 * bar, 7 * bar), 6 * bar);
}

TEST(RepeatPassesTests, ALoopAroundTheEndingsHasBoth)
{
  // ‖: 0 1 [1. 2] :‖ [2. 3] 4
  const RepeatPasses passes = Played({0, 1, 2, 0, 1, 3, 4});
  EXPECT_EQ(passes.LoopStart(bar, 4 * bar, 6 * bar), bar);
}
} // namespace dgk
