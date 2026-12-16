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

#include <optional>
#include <string_view>
#include <variant>

namespace dgk
{
/**
 * A bar as numbered in the score, and where in it: `beat` in quarters, the
 * first being 1 (as Copy note information and the performance references
 * have it); `pass`, which time it is played, from 1, if said.
 */
struct GoToBar
{
  int bar = 1;
  double beat = 1.0;
  std::optional<int> pass;
};

/** A tick with repeats, as Copy note information gives it. */
struct GoToPlayedTick
{
  int tick = 0;
};

/** A time in the recording of the performance played, in seconds. */
struct GoToRecordingTime
{
  double seconds = 0.0;
};

using GoToRequest = std::variant<GoToBar, GoToPlayedTick, GoToRecordingTime>;

/**
 * Where `text` asks to go, if it says: "45", "45 3.5", "45/2" or "45/2 3"
 * (a bar, a beat, a pass); "1:57", "1:57.3" or "117.04 s" (a time in the
 * recording); a line of the performance references ("pedal  258  4.333 down
 * +165", "  45  1.000 R A#4 ..."); or what Copy note information gives
 * (its first "At tick", else its bar and beat).
 */
std::optional<GoToRequest> ParseGoTo(std::string_view text);
} // namespace dgk
