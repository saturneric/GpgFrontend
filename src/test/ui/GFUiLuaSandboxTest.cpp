/**
 * Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
 *
 * This file is part of GpgFrontend.
 *
 * GpgFrontend is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * GpgFrontend is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
 *
 * The initial version of the source code is inherited from
 * the gpg4usb project, which is under GPL-3.0-or-later.
 *
 * All the source code of GpgFrontend was modified and released by
 * Saturneric <eric@bktus.com> starting on May 12, 2021.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */

#include <gtest/gtest.h>

#include <QElapsedTimer>

#include "GpgFrontendTest.h"
#include "ui/lua/LuaState.h"

/**
 * @file GFUiLuaSandboxTest.cpp
 * @brief What a module's UI script cannot reach.
 */

namespace GpgFrontend::Test {

namespace {

using UI::Lua::LuaState;

auto Lua(LuaState& s, const char* code, QString* error = nullptr) -> bool {
  QString local;
  return s.LoadAndRun(QByteArray(code), u"sandbox"_s,
                      error != nullptr ? error : &local);
}

}  // namespace

TEST(LuaSandboxTest, NoLibraryReachesOutsideTheProcess) {
  LuaState s;
  ASSERT_TRUE(s.Ok());
  for (const char* name :
       {"io", "os", "package", "debug", "coroutine", "dofile", "loadfile",
        "load", "loadstring", "require"}) {
    const auto code = QString("assert(%1 == nil, '%1')").arg(name).toUtf8();
    EXPECT_TRUE(Lua(s, code.constData())) << name << " is reachable";
  }
  EXPECT_TRUE(Lua(s, "assert(string.dump == nil)"));
  EXPECT_TRUE(Lua(s, "assert(math.random == nil and math.randomseed == nil)"));
}

TEST(LuaSandboxTest, WhatIsLeftIsOrdinaryLua) {
  LuaState s;
  EXPECT_TRUE(Lua(s, "assert(string.format('%d', 42) == '42')"));
  EXPECT_TRUE(Lua(s, "local t = {3, 1, 2} table.sort(t) assert(t[1] == 1)"));
  EXPECT_TRUE(Lua(s, "assert(math.floor(2.5) == 2)"));
  EXPECT_TRUE(Lua(s, "assert(utf8.len('héllo') == 5)"));
  EXPECT_TRUE(Lua(s, "assert(type(collectgarbage('count')) == 'number')"));
  EXPECT_FALSE(Lua(s, "collectgarbage('collect')"))
      << "only the question that changes nothing";
  EXPECT_TRUE(Lua(s, "print('hello from', 1, true)"));
}

TEST(LuaSandboxTest, OnlyTextIsLoaded) {
  LuaState s;
  QString error;
  // The binary chunk signature. The parser is what gives the language's
  // guarantees; a precompiled chunk would bypass it.
  EXPECT_FALSE(s.LoadAndRun(QByteArray("\x1bLua\x54\x00", 6), "binary",
                            &error));
  EXPECT_TRUE(error.contains("binary")) << error.toStdString();
  EXPECT_FALSE(Lua(s, "this is not lua", &error));
}

// Finalizers run with the instruction budget off, so a __gc that loops hung
// the GUI thread, unload included. Metatables are still fine without one.
TEST(LuaSandboxTest, AFinalizerCannotBeInstalled) {
  LuaState s;
  QString error;
  EXPECT_FALSE(Lua(s, "setmetatable({}, {__gc = function() end})", &error));
  EXPECT_TRUE(error.contains("__gc")) << error.toStdString();
  EXPECT_TRUE(Lua(s,
                  "local t = setmetatable({}, {__index = {x = 1}}) "
                  "assert(t.x == 1)"));
}

// Pattern matching runs in C, beyond the count hook; each call is charged its
// worst case before it runs.
TEST(LuaSandboxTest, PatternMatchingIsBounded) {
  LuaState s;
  EXPECT_TRUE(Lua(s, "assert(('key = value'):match('^(%w+)%s*=%s*(%w+)$'))"));
  EXPECT_TRUE(Lua(s, "assert(string.gsub('a-b', '%-', '+') == 'a+b')"));
  EXPECT_TRUE(Lua(s, "assert(('x-y'):find('[a-z-]+') == 1)"))
      << "a '-' inside a set is a range, not a repetition";
  EXPECT_TRUE(Lua(s, "assert(('a.b'):find('.', 1, true) == 2)"));
  EXPECT_FALSE(Lua(s, "string.find(('a'):rep(70000), 'b')"))
      << "a subject past the limit was matched";
  EXPECT_FALSE(Lua(s, "string.find(('a'):rep(1000), '.-.-.-.-.-b')"))
      << "a pattern with many repetitions was run";
}

// Four repetitions used to be the limit, and allowed: O(n^5) on a 64 KiB
// subject is not a bound.
TEST(LuaSandboxTest, AFourRepetitionPatternIsRefusedBeforeItRuns) {
  LuaState s;
  QString error;
  QElapsedTimer timer;
  timer.start();
  EXPECT_FALSE(Lua(s, "string.find(('a'):rep(60000), '.-.-.-.-b')", &error));
  EXPECT_TRUE(error.contains("too complex")) << error.toStdString();
  EXPECT_FALSE(Lua(s, "string.find(('a'):rep(2000), 'a*a*a*a*b')"));
  EXPECT_FALSE(Lua(s, "string.find(('e'):rep(60000), 1e-05)"))
      << "a number pattern is matched as its string, repetition included";
  EXPECT_LT(timer.elapsed(), 5000);
}

// A call that fits is charged, so a loop of them still ends.
TEST(LuaSandboxTest, ManyAffordablePatternCallsExhaustTheBudget) {
  LuaState s;
  QElapsedTimer timer;
  timer.start();
  EXPECT_FALSE(Lua(s,
                   "local subject = ('a'):rep(200) "
                   "for i = 1, 1e9 do string.find(subject, '.-.-b') end"));
  EXPECT_LT(timer.elapsed(), 5000);
}

// A long literal or set is compared at every start position, and each step of
// a repeated set tests its every character: charged by the pattern's length
// alone, such calls cost about a hundred times what was paid for them.
TEST(LuaSandboxTest, LongLiteralAndSetPatternsAreChargedTheirLength) {
  LuaState s;
  QElapsedTimer timer;
  timer.start();
  QString error;
  EXPECT_FALSE(Lua(s,
                   "local subject = ('a'):rep(65536) "
                   "local pattern = ('a'):rep(127) .. 'b' "
                   "for i = 1, 2000 do string.find(subject, pattern) end",
                   &error));
  EXPECT_TRUE(error.contains("budget") || error.contains("too complex"))
      << error.toStdString();
  EXPECT_FALSE(Lua(s,
                   "local subject = ('a'):rep(65536) "
                   "local set = '[' .. ('b'):rep(120) .. 'a]*c' "
                   "for i = 1, 2000 do string.find(subject, set) end"));
  EXPECT_LT(timer.elapsed(), 5000);

  // Ordinary patterns still fit, many times over.
  EXPECT_TRUE(Lua(s,
                  "for i = 1, 200 do "
                  "assert(('  some text  '):match('^%s*(.-)%s*$') == "
                  "'some text') end"));
}

// table.move loops over the range it is given, in C, and never returned for
// table.move({}, 1, math.maxinteger, 1).
TEST(LuaSandboxTest, TableMoveIsBudgeted) {
  LuaState s;
  QElapsedTimer timer;
  timer.start();
  QString error;
  EXPECT_FALSE(Lua(s, "table.move({}, 1, math.maxinteger, 1)", &error));
  EXPECT_TRUE(error.contains("budget")) << error.toStdString();
  EXPECT_FALSE(Lua(s, "table.move({}, 1, math.maxinteger - 1, 2, {})"));
  EXPECT_FALSE(Lua(s, "pcall(table.move, {}, 1, math.maxinteger, 1) return 1"))
      << "pcall swallowed the exhausted budget";
  EXPECT_LT(timer.elapsed(), 5000);

  EXPECT_TRUE(
      Lua(s,
          "local t = table.move({1, 2, 3}, 1, 3, 2) "
          "assert(t[1] == 1 and t[2] == 1 and t[3] == 2 and t[4] == 3)"));
  EXPECT_TRUE(Lua(s,
                  "local t = table.move({1, 2, 3}, 2, 3, 1) "
                  "assert(t[1] == 2 and t[2] == 3 and t[3] == 3)"));
  EXPECT_TRUE(Lua(s,
                  "local d = table.move({1, 2}, 1, 2, 3, {9}) "
                  "assert(d[1] == 9 and d[3] == 1 and d[4] == 2)"));
  EXPECT_TRUE(Lua(s, "local t = {} assert(table.move({1}, 2, 1, 1, t) == t)"));
  EXPECT_FALSE(Lua(s, "table.move({}, 1.5, 2, 1)"));
  EXPECT_FALSE(Lua(s, "table.move({}, math.mininteger, -1, 1)"));
}

// A metatable's __len can claim any length, and insert, remove and sort
// looped over it in C.
TEST(LuaSandboxTest, ALengthMetamethodCannotHangTheTableLibrary) {
  LuaState s;
  QElapsedTimer timer;
  timer.start();
  const auto* huge =
      "local t = setmetatable({}, {__len = function() "
      "return math.maxinteger - 1 end, __newindex = function() end}) ";
  for (const char* call :
       {"table.insert(t, 1, 'x')", "table.remove(t, 1)", "table.sort(t)"}) {
    const auto code = (QByteArray(huge) + call);
    EXPECT_FALSE(Lua(s, code.constData())) << call;
  }
  EXPECT_FALSE(Lua(s,
                   "local t = setmetatable({}, {__len = function() "
                   "return 0x7ffffffe end, __index = function() return 1 end, "
                   "__newindex = function() end}) table.sort(t)"));
  EXPECT_LT(timer.elapsed(), 5000);

  // An ordinary table with a metatable still behaves as the C versions do.
  EXPECT_TRUE(Lua(s,
                  "local t = setmetatable({1, 2, 3}, {}) "
                  "table.insert(t, 1, 0) assert(t[1] == 0 and t[4] == 3) "
                  "table.insert(t, 4) assert(t[5] == 4) "
                  "assert(table.remove(t) == 4) "
                  "assert(table.remove(t, 1) == 0 and t[1] == 1) "
                  "table.sort(t, function(a, b) return a > b end) "
                  "assert(t[1] == 3 and t[3] == 1)"));
  EXPECT_FALSE(Lua(s, "table.insert(setmetatable({}, {}), 5, 'x')"));
}

TEST(LuaSandboxTest, StringRepIsBudgeted) {
  LuaState s;
  QElapsedTimer timer;
  timer.start();
  EXPECT_FALSE(Lua(s, "string.rep('', math.maxinteger)"));
  EXPECT_LT(timer.elapsed(), 5000);
  EXPECT_TRUE(Lua(s, "assert(('ab'):rep(3, ',') == 'ab,ab,ab')"));
  EXPECT_TRUE(Lua(s, "assert(string.rep('x', 0) == '')"));
}

TEST(LuaSandboxTest, StatesAreIndependent) {
  LuaState a;
  LuaState b;
  EXPECT_TRUE(Lua(a, "shared = 1"));
  EXPECT_TRUE(Lua(b, "assert(shared == nil)"));
}

}  // namespace GpgFrontend::Test
