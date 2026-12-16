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
