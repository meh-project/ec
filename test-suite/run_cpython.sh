#!/usr/bin/env bash
set -euo pipefail

PYTHON="${1:-test-suite/cpython/build-o0/python.exe}"
BUILDDIR="$(dirname "$PYTHON")"

if [ ! -x "$PYTHON" ]; then
	echo "ERROR: $PYTHON not found or not executable" >&2
	exit 1
fi

echo "=== CPython smoke test: $PYTHON ==="
PYTHONPATH="$BUILDDIR/Modules" "$PYTHON" - <<'PYEOF'
import sys, os, gc, math, cmath, json, re, struct, hashlib, zlib, binascii
import collections, itertools, functools, decimal, datetime, dis, unittest, asyncio
import xml.etree.ElementTree as ET
import _json, _struct, _decimal, _datetime, _asyncio, _opcode, _heapq, _bisect, _random, _pickle, _csv, _queue

print("Version:", sys.version.splitlines()[0])

# 1. Core arithmetic, bignums, floats
assert 2 ** 200 == 1606938044258990275541962092341162602522202993782792835301376
assert math.isclose(math.sin(math.pi / 6), 0.5, rel_tol=1e-12)
assert math.isclose(abs(cmath.exp(1j * math.pi) + 1), 0.0, abs_tol=1e-12)
assert decimal.Decimal("0.1") + decimal.Decimal("0.2") == decimal.Decimal("0.3")

# 2. Data structures, comprehensions, closures, generators, decorators
squares = {i: i * i for i in range(100)}
assert sum(squares.values()) == 328350
def make_adder(n):
    def add(x):
        return x + n
    return add
assert make_adder(40)(2) == 42
def fib(limit):
    a, b = 0, 1
    for _ in range(limit):
        yield a
        a, b = b, a + b
assert list(fib(10)) == [0, 1, 1, 2, 3, 5, 8, 13, 21, 34]

# 3. Classes, inheritance, metaclasses, exceptions & tracebacks
class Meta(type):
    def __new__(mcls, name, bases, ns):
        ns["tagged"] = True
        return super().__new__(mcls, name, bases, ns)

class Base(metaclass=Meta):
    def greet(self):
        return "hi"

class Sub(Base):
    def greet(self):
        return super().greet() + "!"

s = Sub()
assert s.tagged and s.greet() == "hi!"
try:
    1 / 0
except ZeroDivisionError as e:
    assert "division by zero" in str(e)
else:
    raise AssertionError("expected ZeroDivisionError")

# 4. Garbage collection cycle collection
a, b = [], []
a.append(b)
b.append(a)
del a, b
collected = gc.collect()
assert collected >= 2

# 5. JSON, regex, struct, zlib, binascii, pickle, hashlib
payload = {"nums": [1, 2, 3.5], "ok": True, "text": "hello 🌍"}
encoded = json.dumps(payload, sort_keys=True)
assert json.loads(encoded) == payload

m = re.match(r"^([a-z]+)-(\d+)$", "cpython-313")
assert m and m.groups() == ("cpython", "313")

packed = struct.pack(">IHd", 0x12345678, 0xABCD, 3.14159)
assert struct.unpack(">IHd", packed) == (0x12345678, 0xABCD, 3.14159)

raw = b"Ennui C compiler builds CPython 3.13! " * 64
comp = zlib.compress(raw)
assert zlib.decompress(comp) == raw
assert binascii.crc32(b"123456789") == 0xCBF43926

assert _pickle.loads(_pickle.dumps(payload)) == payload

assert hashlib.md5(b"abc").hexdigest() == "900150983cd24fb0d6963f7d28e17f72"
assert hashlib.sha1(b"abc").hexdigest() == "a9993e364706816aba3e25717850c26c9cd0d89d"
assert hashlib.sha256(b"abc").hexdigest() == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
assert hashlib.sha3_256(b"abc").hexdigest() == "3a985da74fe225b2045c172d6bd390bd855f086e3e9d525b46bfe24511431532"
assert hashlib.blake2b(b"abc", digest_size=16).hexdigest() == "cf4ab791c62b8d2b2109c90275287816"

# 6. XML (pyexpat + _elementtree)
root = ET.fromstring('<root attr="1"><child>ok</child></root>')
assert root.attrib["attr"] == "1" and root.find("child").text == "ok"

# 7. Datetime, collections, itertools, functools, heapq, bisect, dis
d = datetime.date(2026, 12, 4)
assert (d + datetime.timedelta(days=27)).year == 2026
c = collections.Counter("abracadabra")
assert c["a"] == 5
assert list(itertools.islice(itertools.count(10, 2), 4)) == [10, 12, 14, 16]
assert functools.reduce(lambda x, y: x * y, range(1, 7)) == 720
h = [5, 1, 4, 2, 3]
_heapq.heapify(h)
assert [_heapq.heappop(h) for _ in range(5)] == [1, 2, 3, 4, 5]
assert _bisect.bisect_left([10, 20, 30], 20) == 1
bc = list(dis.get_instructions(lambda x: x + 1))
assert len(bc) > 0

# 8. asyncio
async def coro(x):
    await asyncio.sleep(0)
    return x * 2
async def main_async():
    res = await asyncio.gather(coro(3), coro(4), coro(5))
    return sum(res)
assert asyncio.run(main_async()) == 24

# 9. unittest runner
class SmokeTest(unittest.TestCase):
    def test_math(self):
        self.assertEqual(math.factorial(10), 3628800)
    def test_sort(self):
        rng = _random.Random(42)
        vals = [rng.random() for _ in range(200)]
        self.assertEqual(sorted(vals), sorted(reversed(vals)))

suite = unittest.defaultTestLoader.loadTestsFromTestCase(SmokeTest)
result = unittest.TextTestRunner(verbosity=0).run(suite)
assert result.wasSuccessful()

print("ALL CPYTHON SMOKE TESTS PASSED!")
PYEOF
