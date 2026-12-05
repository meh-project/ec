-- End-to-end smoke test for ec-compiled LuaJIT 2.1 (ARM64 JIT + FFI)
local bit = require("bit")
local ffi = require("ffi")

assert(jit.status() == true, "JIT should be enabled")

-- 1. Hot integer + floating-point loops (exercises JIT trace recording, opt, mcode, icache)
local sum = 0
for i = 1, 100000 do
  sum = sum + i
end
assert(sum == 5000050000)

local fsum = 0.0
for i = 1, 10000 do
  fsum = fsum + math.sqrt(i * i)
end
assert(fsum == 50005000.0)

-- 2. Bitwise library
assert(bit.band(0xff0f, 0x0f0f) == 0x0f0f)
assert(bit.lshift(1, 20) == 1048576)
assert(bit.bswap(0x12345678) == 0x78563412)

-- 3. FFI structs, arrays, pointers, and C calls
ffi.cdef[[
  typedef struct { int32_t x; int32_t y; double scale; } lj_vec_t;
  size_t strlen(const char *s);
]]
local arr = ffi.new("lj_vec_t[100]")
for i = 0, 99 do
  arr[i].x = i
  arr[i].y = i * 2
  arr[i].scale = 0.5
end
local acc = 0.0
for i = 0, 99 do
  acc = acc + (arr[i].x + arr[i].y) * arr[i].scale
end
assert(acc == 7425.0)
assert(tonumber(ffi.C.strlen("hello luajit")) == 12)

-- 4. Closures, recursion, tail calls
local function fib(n)
  if n < 2 then return n end
  return fib(n - 1) + fib(n - 2)
end
assert(fib(22) == 17711)

local function sum_tail(n, a)
  if n == 0 then return a end
  return sum_tail(n - 1, a + n)
end
assert(sum_tail(50000, 0) == 1250025000)

-- 5. Tables, metatables, sorting
local Vec = {}
Vec.__index = Vec
function Vec.new(x, y) return setmetatable({x = x, y = y}, Vec) end
function Vec.__add(a, b) return Vec.new(a.x + b.x, a.y + b.y) end
local v = Vec.new(1.5, 2.5) + Vec.new(2.5, -0.5)
assert(v.x == 4.0 and v.y == 2.0)

local t = {9, 3, 7, 1, 8, 2, 6, 4, 5}
table.sort(t, function(a, b) return a > b end)
for i = 1, 9 do assert(t[i] == 10 - i) end

-- 6. Strings, patterns, format
assert(string.gsub("foo bar baz", "%a+", string.upper) == "FOO BAR BAZ")
assert(string.format("%s=%d %.2f 0x%x", "ans", 42, 3.14159, 255) == "ans=42 3.14 0xff")

-- 7. Coroutines
local co = coroutine.create(function(limit)
  for i = 1, limit do coroutine.yield(i * i) end
  return "done"
end)
for i = 1, 5 do
  local ok, val = coroutine.resume(co, 5)
  assert(ok and val == i * i)
end
local ok_end, res_end = coroutine.resume(co)
assert(ok_end and res_end == "done")

-- 8. Error handling (pcall / xpcall with internal unwind)
local ok_err, msg = pcall(function() error("boom!", 0) end)
assert(not ok_err and msg == "boom!")

local ok_xp, res_xp = xpcall(
  function() return 1 + "nope" end,
  function(e) return "caught:" .. tostring(e) end
)
assert(not ok_xp and string.find(res_xp, "caught:", 1, true) == 1)

-- 9. Bytecode dump & reload
local fn = function(a, b) return a * a + b * b end
local reloaded = assert(loadstring(string.dump(fn)))
assert(reloaded(3, 4) == 25)

print("LUAJIT SMOKE OK (" .. jit.version .. ", " .. jit.arch .. ")")
