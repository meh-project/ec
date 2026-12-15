#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ECP="$ROOT/ecp"
OUT_DIR="$(mktemp -d /tmp/ecp_m6_XXXXXX)"
trap 'rm -rf "$OUT_DIR"' EXIT

echo "=== ecp M6 smoke suite ==="

# 1. Verify default -fno-runtime rejects try/throw/typeid/dynamic_cast
if "$ECP" -O2 "$ROOT/test-suite/cpp_m6/m6_runtime.cpp" -o "$OUT_DIR/should_fail" 2>/dev/null; then
	echo "FAIL: -fno-runtime (default) should reject RTTI/exceptions" >&2
	exit 1
fi
echo "PASS: -fno-runtime default gating"

# 2. M6 runtime suite at -O0 and -O2
"$ECP" -O0 -fruntime "$ROOT/test-suite/cpp_m6/m6_runtime.cpp" -o "$OUT_DIR/m6_rt_o0"
OUT0="$("$OUT_DIR/m6_rt_o0")"
echo "m6_runtime (-O0): $OUT0"
[[ "$OUT0" == "ecp M6 runtime ok=true trace=78 sp=99" ]]
echo "PASS: m6_runtime (-O0)"

"$ECP" -O2 -fruntime "$ROOT/test-suite/cpp_m6/m6_runtime.cpp" -o "$OUT_DIR/m6_rt_o2"
OUT2="$("$OUT_DIR/m6_rt_o2")"
echo "m6_runtime (-O2): $OUT2"
[[ "$OUT2" == "ecp M6 runtime ok=true trace=78 sp=99" ]]
echo "PASS: m6_runtime (-O2)"

# 3. Catch2 v3-style + throwing fmt / nlohmann::json gauntlet
"$ECP" -O2 -fruntime "$ROOT/test-suite/cpp_m6/gauntlet_m6.cpp" -o "$OUT_DIR/gauntlet_m6"
GOUT="$("$OUT_DIR/gauntlet_m6")"
echo "gauntlet_m6 (-O2): $GOUT"
[[ "$GOUT" == *"failed=0"* ]]
echo "PASS: Catch2 v3-style + throwing fmt / nlohmann::json gauntlet"

# 4. Cross-target ELF -c checks (.eh_frame + .gcc_except_tab)
"$ECP" -O2 -fruntime --target=x86_64-linux-musl -c "$ROOT/test-suite/cpp_m6/m6_runtime.cpp" -o "$OUT_DIR/m6_x64.o"
strings "$OUT_DIR/m6_x64.o" | grep -q "^\.eh_frame$"
strings "$OUT_DIR/m6_x64.o" | grep -q "^\.gcc_except_tab$"
echo "PASS: cross-target -c x86_64-linux-musl (.eh_frame + .gcc_except_tab)"

"$ECP" -O2 -fruntime --target=aarch64-linux-musl -c "$ROOT/test-suite/cpp_m6/m6_runtime.cpp" -o "$OUT_DIR/m6_a64.o"
strings "$OUT_DIR/m6_a64.o" | grep -q "^\.eh_frame$"
strings "$OUT_DIR/m6_a64.o" | grep -q "^\.gcc_except_tab$"
echo "PASS: cross-target -c aarch64-linux-musl (.eh_frame + .gcc_except_tab)"

echo "=== All ecp M6 smoke tests passed ==="
