-- End-to-end smoke test for ec-compiled Lua 5.4.7

-- 1. Arithmetic, bitwise ops, floats, math library
assert(6 * 7 == 42)
assert((1 << 40) == 1099511627776)
assert((0xFF0F & 0x0F0F) == 0x0F0F)
assert((~0) == -1)
assert(math.abs(math.sin(math.pi / 2) - 1.0) < 1e-12)
assert(math.abs(math.sqrt(2.0) * math.sqrt(2.0) - 2.0) < 1e-12)
assert(math.floor(-2.3) == -3 and math.ceil(-2.3) == -2)

-- 2. Closures, upvalues, recursion, proper tail calls
local function make_counter(start)
  local n = start
  return function(step)
    n = n + (step or 1)
    return n
  end
end
local c = make_counter(10)
assert(c() == 11 and c(5) == 16 and c(-6) == 10)

local function fib(n)
  if n < 2 then return n end
  return fib(n - 1) + fib(n - 2)
end
assert(fib(20) == 6765)

local function sum_tail(n, acc)
  if n == 0 then return acc end
  return sum_tail(n - 1, acc + n)
end
assert(sum_tail(50000, 0) == 1250025000)

-- 3. Tables, metatables, sorting
local Vec = {}
Vec.__index = Vec
function Vec.new(x, y)
  return setmetatable({x = x, y = y}, Vec)
end
function Vec.__add(a, b)
  return Vec.new(a.x + b.x, a.y + b.y)
end
function Vec.__tostring(v)
  return string.format("(%g,%g)", v.x, v.y)
end
local v = Vec.new(1.5, 2.5) + Vec.new(2.5, -0.5)
assert(v.x == 4.0 and v.y == 2.0 and tostring(v) == "(4,2)")

local arr = {9, 3, 7, 1, 8, 2, 6, 4, 5}
table.sort(arr, function(a, b) return a > b end)
for i = 1, 9 do assert(arr[i] == 10 - i) end

-- 4. Strings, patterns, format, UTF-8
local s = "ec-lua-5.4.7-test"
local maj, min, pat = string.match(s, "(%d+)%.(%d+)%.(%d+)")
assert(maj == "5" and min == "4" and pat == "7")
assert(string.gsub("foo bar baz", "%a+", string.upper) == "FOO BAR BAZ")
assert(string.format("%s=%d %.2f 0x%x", "ans", 42, 3.14159, 255) == "ans=42 3.14 0xff")
assert(utf8.len("hello café π") == 12)

-- 5. Coroutines
local co = coroutine.create(function(limit)
  for i = 1, limit do
    coroutine.yield(i * i)
  end
  return "done"
end)
local squares = {}
for i = 1, 5 do
  local ok, val = coroutine.resume(co, 5)
  assert(ok and val == i * i)
  squares[i] = val
end
local ok_end, res_end = coroutine.resume(co)
assert(ok_end and res_end == "done")
assert(#squares == 5 and squares[5] == 25)

-- 6. Error handling (setjmp / longjmp via pcall / xpcall)
local ok_err, msg = pcall(function() error("boom!", 0) end)
assert(not ok_err and msg == "boom!")

local handled = false
local ok_xp, res_xp = xpcall(
  function() return 1 + "not_a_number" end,
  function(e) handled = true; return "caught:" .. tostring(e) end
)
assert(not ok_xp and handled and string.find(res_xp, "caught:", 1, true) == 1)

-- 7. Garbage collection & finalisers
local finalized = 0
do
  local obj = setmetatable({}, {
    __gc = function() finalized = finalized + 1 end
  })
end
collectgarbage("collect")
assert(finalized == 1)

-- 8. Bytecode dump & reload
local fn = function(a, b) return a * a + b * b end
local dumped = string.dump(fn)
local reloaded = assert(load(dumped))
assert(reloaded(3, 4) == 25)

print("LUA SMOKE OK (" .. _VERSION .. ")")
