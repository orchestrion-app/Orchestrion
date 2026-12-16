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
#include "GoToRequest.h"

#include <gtest/gtest.h>

using namespace dgk;

namespace
{
GoToBar Bar(std::string_view text)
{
  const auto request = ParseGoTo(text);
  EXPECT_TRUE(request && std::holds_alternative<GoToBar>(*request)) << text;
  return request && std::holds_alternative<GoToBar>(*request)
             ? std::get<GoToBar>(*request)
             : GoToBar{};
}

double Seconds(std::string_view text)
{
  const auto request = ParseGoTo(text);
  EXPECT_TRUE(request && std::holds_alternative<GoToRecordingTime>(*request))
      << text;
  return request && std::holds_alternative<GoToRecordingTime>(*request)
             ? std::get<GoToRecordingTime>(*request).seconds
             : -1.0;
}
} // namespace

TEST(GoToRequestTests, ReadsABarItsPassAndABeat)
{
  EXPECT_EQ(Bar("45").bar, 45);
  EXPECT_DOUBLE_EQ(Bar("45").beat, 1.0);
  EXPECT_FALSE(Bar("45").pass);
  EXPECT_DOUBLE_EQ(Bar(" 45 3.5 ").beat, 3.5);
  EXPECT_EQ(*Bar("45/2").pass, 2);
  EXPECT_DOUBLE_EQ(Bar("45 / 2 3").beat, 3.0);
  EXPECT_DOUBLE_EQ(Bar("bar 12, beat 2").beat, 2.0);
  EXPECT_FALSE(ParseGoTo("45 0.5"));
  EXPECT_FALSE(ParseGoTo("45/0"));
  EXPECT_FALSE(ParseGoTo("forty-five"));
  EXPECT_FALSE(ParseGoTo(""));
}

TEST(GoToRequestTests, ReadsATimeInTheRecording)
{
  EXPECT_DOUBLE_EQ(Seconds("1:57"), 117.0);
  EXPECT_DOUBLE_EQ(Seconds("1:57.5"), 117.5);
  EXPECT_DOUBLE_EQ(Seconds("117.04 s"), 117.04);
  EXPECT_DOUBLE_EQ(Seconds("83s"), 83.0);
}

TEST(GoToRequestTests, ReadsALineOfTheReferences)
{
  const GoToBar pedal = Bar("pedal  258  4.333 down  +165");
  EXPECT_EQ(pedal.bar, 258);
  EXPECT_DOUBLE_EQ(pedal.beat, 4.333);
  const GoToBar note = Bar("  45  1.000 R A#4     +0   163 v88");
  EXPECT_EQ(note.bar, 45);
  EXPECT_DOUBLE_EQ(note.beat, 1.0);
}

TEST(GoToRequestTests, ReadsCopiedNoteInformation)
{
  const auto played = ParseGoTo(
      "chopin-nocturne-op9-3.mxl\n"
      "Bar 45, beat 1, staff 1, voice 2: A#4 (MIDI 70)\n"
      "At tick 63600: played as A#4 at 117.036 s, velocity 88; its chord "
      "struck at 117.036 s\n"
      "At tick 90000: not played");
  ASSERT_TRUE(played && std::holds_alternative<GoToPlayedTick>(*played));
  EXPECT_EQ(std::get<GoToPlayedTick>(*played).tick, 63600);
  const GoToBar written =
      Bar("Bar 57, beat 1.5, staff 2, voice 2: E4 (MIDI 64)\n"
          "No performance played");
  EXPECT_EQ(written.bar, 57);
  EXPECT_DOUBLE_EQ(written.beat, 1.5);
}
