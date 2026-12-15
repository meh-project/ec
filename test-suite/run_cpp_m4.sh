#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ECP="$ROOT/ecp"
TMP="$(mktemp -d /tmp/ecp_m4.XXXXXX)"
trap 'rm -rf "$TMP"' EXIT

echo "=== ecp M4 smoke suite ==="

# 1. Build & run main M4 polymorphism, lambdas & extended libecxx test
"$ECP" -O2 -fmodules-cache-path="$TMP/cache" "$ROOT/test-suite/cpp_m4/main.cpp" -o "$TMP/m4_main"
OUT="$("$TMP/m4_main")"
echo "m4_main output: $OUT"
if [ "$OUT" != "ecp M4 ok=true shared=1000 area=12" ]; then
	echo "FAIL: unexpected m4_main output: $OUT"
	exit 1
fi
echo "PASS: m4_main (inheritance, virtual dispatch, thunks, friend, lambdas, noexcept, function, format, map, unordered_map, filesystem, thread/mutex)"

# 1b. Cross-BMI polymorphic inheritance & secondary-base virtual delete across separate modules
"$ECP" -O2 -c --bmi-dir="$TMP/bmi" "$ROOT/test-suite/cpp_m4/poly_base.cppm" -o "$TMP/poly_base.o"
"$ECP" -O2 -c --bmi-dir="$TMP/bmi" "$ROOT/test-suite/cpp_m4/poly_use.cpp" -o "$TMP/poly_use.o"
"$ECP" -O2 "$TMP/poly_base.o" "$TMP/poly_use.o" -o "$TMP/m4_poly_bmi"
"$TMP/m4_poly_bmi"
echo "PASS: m4_poly_bmi (cross-BMI vtable slot ordering + cross-module secondary-base virtual delete)"

# 2. Cross-target object compilation (-c) for x86_64-linux-musl and aarch64-linux-musl
"$ECP" -O2 -c --target=x86_64-linux-musl -fmodules-cache-path="$TMP/cache" "$ROOT/test-suite/cpp_m4/main.cpp" -o "$TMP/m4_x64.o"
test -s "$TMP/m4_x64.o"
echo "PASS: cross-target -c x86_64-linux-musl"

"$ECP" -O2 -c --target=aarch64-linux-musl -fmodules-cache-path="$TMP/cache" "$ROOT/test-suite/cpp_m4/main.cpp" -o "$TMP/m4_arm64.o"
test -s "$TMP/m4_arm64.o"
echo "PASS: cross-target -c aarch64-linux-musl"

echo "=== All ecp M4 smoke tests passed ==="
