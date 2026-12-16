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

  // Copy note information: where the note is played, else where written.
  if (std::regex_search(s, m, std::regex{R"(\bat tick (\d+))", icase}))
    return GoToPlayedTick{std::stoi(m[1])};
  if (std::regex_search(
          s, m, std::regex{R"(\bbar (\d+),\s*beat (\d+(?:\.\d+)?))", icase}))
    return GoToBar{std::stoi(m[1]), std::stod(m[2]), std::nullopt};

  // A time in the recording.
  if (std::regex_match(s, m,
                       std::regex{R"(\s*(\d+):(\d{1,2}(?:\.\d+)?)\s*)"}))
    return GoToRecordingTime{std::stoi(m[1]) * 60.0 + std::stod(m[2])};
  if (std::regex_match(s, m,
                       std::regex{R"(\s*(\d+(?:\.\d+)?)\s*s(ec(onds?)?)?\s*)",
                                  icase}))
    return GoToRecordingTime{std::stod(m[1])};

  // A line of the references: the bar and beat, what follows them aside.
  if (std::regex_search(
          s, m,
          std::regex{R"(^\s*(?:pedal\s+)?(\d+)\s+(\d+\.\d+)\s+(?:[LR]|down|up)\b)",
                     icase}))
    return GoToBar{std::stoi(m[1]), std::stod(m[2]), std::nullopt};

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
