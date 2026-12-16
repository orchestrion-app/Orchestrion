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
 * first being 1; `pass`, which time it is played, from 1, if said.
 */
struct GoToBar
{
  int bar = 1;
  double beat = 1.0;
  std::optional<int> pass;
};

using GoToRequest = std::variant<GoToBar>;

/**
 * Where `text` asks to go, if it says: "45", "45 3.5", "45/2" or "45/2 3"
 * (a bar, a beat, a pass), "bar 45, beat 3.5".
 */
std::optional<GoToRequest> ParseGoTo(std::string_view text);
} // namespace dgk
