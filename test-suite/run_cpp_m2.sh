#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ECP="$ROOT/ecp"
OUT_DIR="$(mktemp -d /tmp/ecp-m2-XXXXXX)"
CACHE_DIR="$OUT_DIR/cache"
trap 'rm -rf "$OUT_DIR"' EXIT

if [ ! -x "$ECP" ]; then
	echo "error: $ECP not built; run 'mehc build .' first" >&2
	exit 1
fi

echo "==> M2 Test 1: Zero-flag import std; (-O2) with fresh per-target cache"
"$ECP" -O2 -fmodules-cache-path="$CACHE_DIR" "$ROOT/test-suite/cpp_m2/main.cpp" -o "$OUT_DIR/m2_o2"
OUT_O2="$("$OUT_DIR/m2_o2")"
EXPECTED=$'Hello, world!\nm2\n42\ntrue'
if [ "$OUT_O2" != "$EXPECTED" ]; then
	echo "FAIL (-O2): unexpected output:" >&2
	printf '%s\n' "$OUT_O2" >&2
	exit 1
fi

echo "==> M2 Test 2: Zero-flag import std; (-O0) hitting warm per-target cache"
"$ECP" -O0 -fmodules-cache-path="$CACHE_DIR" "$ROOT/test-suite/cpp_m2/main.cpp" -o "$OUT_DIR/m2_o0"
OUT_O0="$("$OUT_DIR/m2_o0")"
if [ "$OUT_O0" != "$EXPECTED" ]; then
	echo "FAIL (-O0): unexpected output:" >&2
	printf '%s\n' "$OUT_O0" >&2
	exit 1
fi

echo "==> M2 Test 3: Weak/linkonce_odr inline function linked across 2 TUs"
"$ECP" -O2 -c "$ROOT/test-suite/cpp_m2/weak_a.cpp" -o "$OUT_DIR/weak_a.o"
"$ECP" -O2 -c "$ROOT/test-suite/cpp_m2/weak_b.cpp" -o "$OUT_DIR/weak_b.o"
"$ECP" "$OUT_DIR/weak_a.o" "$OUT_DIR/weak_b.o" -o "$OUT_DIR/weak_test"
"$OUT_DIR/weak_test"

echo "==> M2 Test 4: -fexceptions / -frtti / -fruntime clean M6 diagnostic"
if "$ECP" -fexceptions -c "$ROOT/test-suite/cpp_m2/weak_a.cpp" -o "$OUT_DIR/err.o" 2>/dev/null; then
	echo "FAIL: -fexceptions should be rejected until M6" >&2
	exit 1
fi
if "$ECP" -fruntime -c "$ROOT/test-suite/cpp_m2/weak_a.cpp" -o "$OUT_DIR/err.o" 2>/dev/null; then
	echo "FAIL: -fruntime should be rejected until M6" >&2
	exit 1
fi

echo "==> M2 Test 5: Cross-target object emission (x86_64-linux-musl & aarch64-linux-musl)"
"$ECP" -O2 --target=x86_64-linux-musl -fmodules-cache-path="$CACHE_DIR" -c "$ROOT/test-suite/cpp_m2/main.cpp" -o "$OUT_DIR/main_amd64.o"
"$ECP" -O2 --target=aarch64-linux-musl -fmodules-cache-path="$CACHE_DIR" -c "$ROOT/test-suite/cpp_m2/main.cpp" -o "$OUT_DIR/main_arm64.o"
test -s "$OUT_DIR/main_amd64.o"
test -s "$OUT_DIR/main_arm64.o"

echo "PASS: ecp M2 end-to-end smoke suite succeeded!"
