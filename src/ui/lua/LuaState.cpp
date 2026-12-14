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

#include "LuaState.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

#include "LuaBinding.h"

extern "C" {
#include "lualib.h"
}

namespace GpgFrontend::UI::Lua {

namespace {

/// Instructions between two budget checks. Small enough that an exhausted
/// budget is noticed promptly, large enough to cost nothing measurable.
constexpr int kHookStep = 1000;

auto Panic(lua_State* L) -> int {
  // Unreachable by construction: every entry is protected. Reaching it means
  // an unprotected call slipped in, and continuing would be undefined.
  const char* msg = lua_type(L, -1) == LUA_TSTRING ? lua_tostring(L, -1) : "?";
  qFatal("unprotected Lua error: %s", msg);
  return 0;
}

/// `print`, to the module's log line rather than to stdout.
void PrintImpl(lua_State* L, BindingOutcome& out) {
  QString line;
  const bool ok = Protected(L, [&line](lua_State* S) -> int {
    const int n = lua_gettop(S);
    for (int i = 1; i <= n; ++i) {
      size_t len = 0;
      // luaL_tolstring honours __tostring; it may raise, which is why this
      // is inside Protected and assigns straight into the captured string.
      const char* s = luaL_tolstring(S, i, &len);
      if (i > 1) line += QLatin1Char('\t');
      line += QString::fromUtf8(s, static_cast<int>(len));
      lua_pop(S, 1);
    }
    return 0;
  }, &out);
  if (!ok) return;
  const auto* state = LuaState::Of(L);
  LOG_I() << (state != nullptr ? state->LogPrefix() : QString()) << line;
  out.nret = 0;
}

/// collectgarbage, reduced to the one question that changes nothing.
void CollectGarbageImpl(lua_State* L, BindingOutcome& out) {
  int kb = 0;
  bool is_count = false;
  const bool ok = Protected(L, [&](lua_State* S) -> int {
    size_t n = 0;
    const char* opt =
        lua_type(S, 1) == LUA_TSTRING ? lua_tolstring(S, 1, &n) : "count";
    is_count = std::strcmp(opt, "count") == 0;
    kb = lua_gc(S, LUA_GCCOUNT);
    return 0;
  }, &out);
  if (!ok) return;
  if (!is_count) {
    out.Fail("collectgarbage: only \"count\" is available");
    return;
  }
  Protected(L, [kb](lua_State* S) -> int {
    lua_pushnumber(S, static_cast<lua_Number>(kb));
    return 1;
  }, &out);
  out.nret = out.failed ? 0 : 1;
}

/// For the pcall/xpcall wrappers: has this entry run out?
void BudgetExhaustedImpl(lua_State* L, BindingOutcome& out) {
  const auto* state = LuaState::Of(L);
  const bool exhausted = state != nullptr && state->BudgetExhausted();
  Protected(L, [exhausted](lua_State* S) -> int {
    lua_pushboolean(S, exhausted ? 1 : 0);
    return 1;
  }, &out);
  out.nret = out.failed ? 0 : 1;
}

/// For the library wrappers: charge work done in C, where the count hook never
/// runs, to this entry's budget. Answers false, charging nothing, when the
/// work would not fit in what is left.
void ChargeImpl(lua_State* L, BindingOutcome& out) {
  lua_Number cost = 0;
  const bool ok = Protected(
      L,
      [&cost](lua_State* S) -> int {
        cost = lua_tonumber(S, 1);
        return 0;
      },
      &out);
  if (!ok) return;
  auto* state = LuaState::Of(L);
  const bool fits = state != nullptr && state->TryCharge(cost);
  Protected(
      L,
      [fits](lua_State* S) -> int {
        lua_pushboolean(S, fits ? 1 : 0);
        return 1;
      },
      &out);
  out.nret = out.failed ? 0 : 1;
}

/**
 * pcall and xpcall, made unable to swallow an exhausted budget. The count
 * hook raises an ordinary Lua error, and a script that wrapped its loop in
 * pcall would catch it, loop again, and be caught again -- for ever, since
 * the hook's errors land almost always inside the protected part. Once the
 * budget is gone, the wrappers re-raise on the way out, so the error reaches
 * the Host whatever the script does.
 */
constexpr const char* kGuardedPcall = R"lua(
local exhausted, charge = ...
local raw_pcall, raw_xpcall = pcall, xpcall
local pack, unpack, err = table.pack, table.unpack, error
local function settle(r)
  if exhausted() then err("instruction budget exhausted", 0) end
  return unpack(r, 1, r.n)
end
pcall = function(...) return settle(pack(raw_pcall(...))) end
xpcall = function(...) return settle(pack(raw_xpcall(...))) end

-- Finalizers run with hooks disabled (Lua 5.4), so a __gc loop was beyond the
-- instruction budget and hung the GUI thread, unload included. An object is
-- only marked for finalization if __gc is there when the metatable is set.
local raw_setmetatable, rawget, type = setmetatable, rawget, type
local getmetatable, select = getmetatable, select
local tointeger, ult, maxinteger = math.tointeger, math.ult, math.maxinteger
local mtype = math.type
setmetatable = function(t, mt)
  if type(mt) == "table" and rawget(mt, "__gc") ~= nil then
    err("__gc is not available", 2)
  end
  return raw_setmetatable(t, mt)
end

-- Library loops run in C, where the count hook never fires. Their work is
-- charged to the budget up front, or the loop runs in Lua, where it counts.
-- One instruction is charged per this many steps of C work.
local kStepsPerInstruction = 64

local function int_arg(v, i, fname)
  local n = tointeger(v)
  if n == nil then
    err("bad argument #" .. i .. " to '" .. fname .. "' (number has no " ..
        "integer representation)", 3)
  end
  return n
end

local function length(t)
  local n = #t
  if mtype(n) ~= "integer" then err("object length is not an integer", 3) end
  return n
end

-- table.insert, table.remove and table.sort on a table with a metatable: its
-- __len can claim any length, and the C loops over it never end. A plain
-- table's length is what it holds, so those still run in C.
local tbl = table
local raw_insert, raw_remove, raw_sort = tbl.insert, tbl.remove, tbl.sort
tbl.insert = function(t, ...)
  if type(t) ~= "table" or getmetatable(t) == nil then
    return raw_insert(t, ...)
  end
  local nargs = select("#", ...)
  local e = length(t) + 1
  if nargs == 1 then
    t[e] = ...
    return
  end
  if nargs ~= 2 then err("wrong number of arguments to 'insert'", 2) end
  local pos, v = ...
  pos = int_arg(pos, 2, "insert")
  if not ult(pos - 1, e) then
    err("bad argument #2 to 'insert' (position out of bounds)", 2)
  end
  for i = e, pos + 1, -1 do t[i] = t[i - 1] end
  t[pos] = v
end
tbl.remove = function(t, ...)
  if type(t) ~= "table" or getmetatable(t) == nil then
    return raw_remove(t, ...)
  end
  local size = length(t)
  local pos = size
  if select("#", ...) > 0 and (...) ~= nil then
    pos = int_arg((...), 2, "remove")
  end
  if pos ~= size and ult(size, pos - 1) then
    err("bad argument #2 to 'remove' (position out of bounds)", 2)
  end
  local result = t[pos]
  while pos < size do
    t[pos] = t[pos + 1]
    pos = pos + 1
  end
  t[pos] = nil
  return result
end
tbl.sort = function(t, comp)
  if type(t) ~= "table" or getmetatable(t) == nil then
    return raw_sort(t, comp)
  end
  local n = length(t)
  if n >= 0x7fffffff then err("bad argument #1 to 'sort' (array too big)", 2) end
  local copy = {}
  for i = 1, n do copy[i] = t[i] end
  raw_sort(raw_setmetatable(copy, { __len = function() return n end }), comp)
  for i = 1, n do t[i] = copy[i] end
end

-- table.move takes its range from the caller, so even a plain table loops for
-- as long as the range says: table.move({}, 1, math.maxinteger, 2) never
-- returned. In Lua, every element counts.
tbl.move = function(a1, f, e, t, a2)
  f, e, t = int_arg(f, 2, "move"), int_arg(e, 3, "move"), int_arg(t, 4, "move")
  local dest = a2
  if dest == nil then dest = a1 end
  if type(a1) ~= "table" then
    err("bad argument #1 to 'move' (table expected, got " .. type(a1) .. ")", 2)
  end
  if type(dest) ~= "table" then
    err("bad argument #5 to 'move' (table expected, got " .. type(dest) .. ")",
        2)
  end
  if e >= f then
    if not (f > 0 or e < maxinteger + f) then
      err("bad argument #3 to 'move' (too many elements to move)", 2)
    end
    local n = e - f + 1
    if not (t <= maxinteger - n + 1) then
      err("bad argument #4 to 'move' (destination wrap around)", 2)
    end
    if t > e or t <= f or (a2 ~= nil and a1 ~= a2) then
      for i = 0, n - 1 do dest[t + i] = a1[f + i] end
    else
      for i = n - 1, 0, -1 do dest[t + i] = a1[f + i] end
    end
  end
  return dest
end

-- Pattern matching runs in C, and patterns like ".-.-.-x" are polynomial in
-- the subject. Each call is charged its worst case before it runs: one factor
-- of the subject length per unbounded repetition (and per %b or back
-- reference), times what one step of it tests (a set tests each of its
-- characters), two per '?', plus one step per item of the pattern, and all of
-- that once more for every start position when the pattern is not anchored.
-- A call that does not fit is refused.
local str, tostring = string, tostring
local sbyte = str.byte
local kMaxSubject, kMaxPattern = 64 * 1024, 128

-- One past the ']' closing the set that opens at p[i]; a '-' in there is a
-- range, not a repetition.
local function set_end(p, i, m)
  local j = i + 1
  if sbyte(p, j) == 94 then j = j + 1 end -- '^'
  repeat
    if j > m then return m + 1 end
    local c = sbyte(p, j)
    j = j + 1
    if c == 37 and j <= m then j = j + 1 end -- '%x'
  until sbyte(p, j) == 93 -- ']'
  return j + 1
end

local function pattern_cost(n, p)
  -- items: what one attempt at a start position compares at most; last: what
  -- the item a repetition repeats tests per character.
  local m, i, work, items, last = #p, 1, 1.0, 0, 1
  local anchored = sbyte(p, 1) == 94
  if anchored then i = 2 end
  while i <= m do
    local c = sbyte(p, i)
    if c == 37 then -- '%'
      local d = sbyte(p, i + 1)
      if d == 98 then -- %bxy scans
        work = work * (n + 1)
        last = 1
        i = i + 4
      elseif d == 102 then -- %f[set]
        local j = set_end(p, i + 2, m)
        last = j - i
        i = j
      else
        if d ~= nil and d >= 49 and d <= 57 then work = work * (n + 1) end
        last = 1
        i = i + 2
      end
      items = items + last
    elseif c == 91 then -- '['
      local j = set_end(p, i, m)
      last = j - i
      items = items + last
      i = j
    elseif c == 42 or c == 43 or c == 45 then -- '*', '+', '-'
      work = work * (n + 1) * last
      i = i + 1
    elseif c == 63 then -- '?'
      work = work * 2
      i = i + 1
    else
      last = 1
      items = items + 1
      i = i + 1
    end
  end
  work = work + items
  if not anchored then work = work * (n + 1) end
  return work
end

local function check(subject, pattern, plain)
  -- A number is matched as its string, and "1e-05" holds a repetition.
  if type(subject) == "number" then subject = tostring(subject) end
  if type(pattern) == "number" then pattern = tostring(pattern) end
  local n = 0
  if type(subject) == "string" then n = #subject end
  if n > kMaxSubject then err("string too long for pattern matching", 3) end
  if type(pattern) ~= "string" then return end
  if #pattern > kMaxPattern then err("pattern too long", 3) end
  local work
  if plain then
    work = (n + 1.0) * (#pattern + 1)
  else
    work = pattern_cost(n, pattern)
  end
  if not charge(work / kStepsPerInstruction) then
    err("pattern too complex", 3)
  end
end
local raw_find = str.find
str.find = function(subject, pattern, init, plain, ...)
  check(subject, pattern, plain)
  return raw_find(subject, pattern, init, plain, ...)
end
for _, name in ipairs({ "match", "gmatch", "gsub" }) do
  local raw = str[name]
  str[name] = function(subject, pattern, ...)
    check(subject, pattern, false)
    return raw(subject, pattern, ...)
  end
end

-- string.rep loops once per copy even when the copies are empty, so
-- ("").rep("", math.maxinteger) never returned.
local raw_rep = str.rep
str.rep = function(s, n, ...)
  local count = tointeger(n)
  if count ~= nil and count > 0 and
      not charge(count / kStepsPerInstruction) then
    err("string.rep: too many repetitions", 2)
  end
  return raw_rep(s, n, ...)
end
)lua";

}  // namespace

LuaState::LuaState() : LuaState(Limits{}) {}

LuaState::LuaState(Limits limits) : limits_(limits) {
  alloc_.limit = limits_.memory_bytes;
  l_ = lua_newstate(&LuaState::Allocate, &alloc_);
  if (l_ == nullptr) return;

  *static_cast<LuaState**>(lua_getextraspace(l_)) = this;
  lua_atpanic(l_, &Panic);
  lua_sethook(l_, &LuaState::BudgetHook, LUA_MASKCOUNT, kHookStep);

  if (!OpenSandbox()) {
    lua_close(l_);
    l_ = nullptr;
  }
}

LuaState::~LuaState() {
  if (l_ != nullptr) lua_close(l_);
}

auto LuaState::Of(lua_State* L) -> LuaState* {
  return *static_cast<LuaState**>(lua_getextraspace(L));
}

auto LuaState::Allocate(void* ud, void* ptr, size_t osize, size_t nsize)
    -> void* {
  auto* a = static_cast<Allocator*>(ud);
  // For a new block Lua passes a type tag in osize, not a size.
  const size_t old_size = ptr == nullptr ? 0 : osize;

  if (nsize == 0) {
    std::free(ptr);
    a->used -= old_size;
    return nullptr;
  }

  // Lua requires that shrinking never fails; only growth is refused.
  if (nsize > old_size) {
    if (a->fail_at != 0 && ++a->count >= a->fail_at) return nullptr;
    if (a->used - old_size + nsize > a->limit) return nullptr;
  }

  void* block = std::realloc(ptr, nsize);
  if (block == nullptr) return nullptr;
  a->used = a->used - old_size + nsize;
  return block;
}

void LuaState::BudgetHook(lua_State* L, lua_Debug* /*ar*/) {
  // Plain data only in this frame: luaL_error longjmps from here.
  auto* self = Of(L);
  self->budget_ -= kHookStep;
  if (self->budget_ <= 0) {
    luaL_error(L, "instruction budget exhausted");
  }
}

void LuaState::ArmBudget(long instructions) { budget_ = instructions; }

auto LuaState::TryCharge(double instructions) -> bool {
  // NaN fails both comparisons and is refused with everything else that is
  // not a cost this entry can still pay.
  if (!(instructions >= 0) || !(instructions < static_cast<double>(budget_))) {
    return false;
  }
  budget_ -= static_cast<long>(std::ceil(instructions));
  return true;
}

void LuaState::FailAllocationAfter(size_t n) {
  alloc_.count = 0;
  alloc_.fail_at = n;
}

auto LuaState::OpenSandbox() -> bool {
  ArmBudget(limits_.load_budget);
  return Protected(l_, [](lua_State* L) -> int {
    luaL_requiref(L, LUA_GNAME, luaopen_base, 1);
    luaL_requiref(L, LUA_STRLIBNAME, luaopen_string, 1);
    luaL_requiref(L, LUA_TABLIBNAME, luaopen_table, 1);
    luaL_requiref(L, LUA_MATHLIBNAME, luaopen_math, 1);
    luaL_requiref(L, LUA_UTF8LIBNAME, luaopen_utf8, 1);
    lua_settop(L, 0);

    // Everything that loads code from elsewhere, or reaches bytecode.
    for (const char* name : {"dofile", "loadfile", "load", "loadstring",
                             "require"}) {
      lua_pushnil(L);
      lua_setglobal(L, name);
    }
    lua_getglobal(L, LUA_STRLIBNAME);
    lua_pushnil(L);
    lua_setfield(L, -2, "dump");
    lua_pop(L, 1);

    // Deterministic: no source of randomness.
    lua_getglobal(L, LUA_MATHLIBNAME);
    lua_pushnil(L);
    lua_setfield(L, -2, "random");
    lua_pushnil(L);
    lua_setfield(L, -2, "randomseed");
    lua_pop(L, 1);

    lua_pushcfunction(L, &LuaBinding<&CollectGarbageImpl>);
    lua_setglobal(L, "collectgarbage");
    lua_pushcfunction(L, &LuaBinding<&PrintImpl>);
    lua_setglobal(L, "print");

    if (luaL_loadbufferx(L, kGuardedPcall, std::strlen(kGuardedPcall),
                         "=sandbox", "t") != LUA_OK) {
      return lua_error(L);
    }
    lua_pushcfunction(L, &LuaBinding<&BudgetExhaustedImpl>);
    lua_pushcfunction(L, &LuaBinding<&ChargeImpl>);
    lua_call(L, 2, 0);
    return 0;
  });
}

auto LuaState::LoadAndRun(const QByteArray& source, const QString& chunk_name,
                          QString* error) -> bool {
  if (l_ == nullptr) {
    if (error != nullptr) *error = u"no Lua state"_s;
    return false;
  }
  const auto name = ("=" + chunk_name).toUtf8();
  BindingOutcome out;
  ArmBudget(limits_.load_budget);
  const bool ok = Protected(l_, [&source, &name](lua_State* L) -> int {
    // "t": text only. A binary chunk would bypass the parser, and with it
    // every guarantee the language gives about what a script can do.
    if (luaL_loadbufferx(L, source.constData(),
                         static_cast<size_t>(source.size()),
                         name.constData(), "t") != LUA_OK) {
      return lua_error(L);
    }
    lua_call(L, 0, 0);
    return 0;
  }, &out);
  if (!ok && error != nullptr) *error = QString::fromUtf8(out.message.data());
  return ok;
}

}  // namespace GpgFrontend::UI::Lua
