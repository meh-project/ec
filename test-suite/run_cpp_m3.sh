#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ECP="$ROOT/ecp"
TMP="$(mktemp -d /tmp/ecp_m3.XXXXXX)"
trap 'rm -rf "$TMP"' EXIT

echo "=== ecp M3 smoke suite ==="

# 1. Build & run main M3 generic libecxx + language test (auto-building std cache)
"$ECP" -O2 -fmodules-cache-path="$TMP/cache" "$ROOT/test-suite/cpp_m3/main.cpp" -o "$TMP/m3_main"
OUT="$("$TMP/m3_main")"
echo "m3_main output: $OUT"
if [ "$OUT" != "ecp M3 ok=true ans=42" ]; then
	echo "FAIL: unexpected m3_main output: $OUT"
	exit 1
fi
echo "PASS: m3_main (type_traits, concepts, constexpr, union, alignas, pair, tuple, array, span, vector, unique_ptr, optional, expected, algorithm, variadic println)"

# 2. Multi-TU weak template instantiation link test (two TUs instantiating std::vector<int> and std::min<int>)
"$ECP" -O2 -fmodules-cache-path="$TMP/cache" "$ROOT/test-suite/cpp_m3/tpl_a.cpp" "$ROOT/test-suite/cpp_m3/tpl_b.cpp" -o "$TMP/m3_multi"
OUT2="$("$TMP/m3_multi")"
echo "m3_multi output: $OUT2"
if [ "$OUT2" != "multi-tu weak templates ok=17" ]; then
	echo "FAIL: unexpected m3_multi output: $OUT2"
	exit 1
fi
echo "PASS: multi-TU weak template deduplication"

# 3. Cross-target object compilation (-c) for x86_64-linux-musl and aarch64-linux-musl
"$ECP" -O2 -c --target=x86_64-linux-musl -fmodules-cache-path="$TMP/cache" "$ROOT/test-suite/cpp_m3/main.cpp" -o "$TMP/m3_x64.o"
test -s "$TMP/m3_x64.o"
echo "PASS: cross-target -c x86_64-linux-musl"

"$ECP" -O2 -c --target=aarch64-linux-musl -fmodules-cache-path="$TMP/cache" "$ROOT/test-suite/cpp_m3/main.cpp" -o "$TMP/m3_arm64.o"
test -s "$TMP/m3_arm64.o"
echo "PASS: cross-target -c aarch64-linux-musl"

echo "=== All ecp M3 smoke tests passed ==="
