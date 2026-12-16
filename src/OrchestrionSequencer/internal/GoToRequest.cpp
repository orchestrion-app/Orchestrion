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

#include <regex>
#include <string>

namespace dgk
{
std::optional<GoToRequest> ParseGoTo(std::string_view text)
{
  const std::string s{text};
  std::smatch m;
  const auto icase = std::regex::icase;

  // A bar, its pass, a beat.
  if (std::regex_match(
          s, m,
          std::regex{
              R"(\s*(?:bar\s*)?(\d+)(?:\s*/\s*(\d+))?(?:[\s,]+(?:beat\s*)?(\d+(?:\.\d+)?))?\s*)",
              icase}))
  {
    GoToBar bar{std::stoi(m[1]), 1.0, std::nullopt};
    if (m[2].matched)
      bar.pass = std::stoi(m[2]);
    if (m[3].matched)
      bar.beat = std::stod(m[3]);
    if (bar.bar < 0 || bar.beat < 1.0 || (bar.pass && *bar.pass < 1))
      return std::nullopt;
    return bar;
  }
  return std::nullopt;
}
} // namespace dgk
