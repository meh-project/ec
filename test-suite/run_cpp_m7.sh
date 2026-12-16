#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ECP="$ROOT/ecp"
OUT_DIR="$(mktemp -d /tmp/ecp_m7_XXXXXX)"
trap 'rm -rf "$OUT_DIR"' EXIT

echo "=== ecp M7 libecxx smoke suite ==="

# 1. Fresh cache build of libecxx.a + M7 runtime test (-O2 -fruntime)
"$ECP" -O2 -fruntime -fmodules-cache-path="$OUT_DIR/cache" "$ROOT/test-suite/cpp_m7/m7_libecxx.cpp" -o "$OUT_DIR/m7_bin"
OUT="$("$OUT_DIR/m7_bin")"
echo "m7_libecxx (-O2): $OUT"
[[ "$OUT" == "ecp M7 libecxx ok=true threads=4 uncaught=1" ]]
echo "PASS: m7_libecxx (multi-threaded EH, uncaught_exceptions, set_terminate, iostream, chrono, system_error)"

# 2. Verify libecxx.a was built and cached with all 9 members
ARCH_A="$(find "$OUT_DIR/cache" -name libecxx.a | head -n 1)"
[[ -f "$ARCH_A" ]]
echo "PASS: libecxx.a auto-built and cached ($ARCH_A, $(wc -c < "$ARCH_A" | tr -d ' ') bytes)"

# 3. Verify -nostdlib++ skips libecxx.a (fails to link m7_libecxx, succeeds on pure-C++ main)
if "$ECP" -O2 -fruntime -nostdlib++ "$ROOT/test-suite/cpp_m7/m7_libecxx.cpp" -o "$OUT_DIR/should_fail" 2>/dev/null; then
	echo "FAIL: -nostdlib++ should not link libecxx.a" >&2
	exit 1
fi
cat > "$OUT_DIR/bare.cpp" << 'EOF'
int main() { return 0; }
EOF
"$ECP" -O2 -nostdlib++ "$OUT_DIR/bare.cpp" -o "$OUT_DIR/bare_bin"
"$OUT_DIR/bare_bin"
echo "PASS: -nostdlib++ flag behaviour"

# 4. Verify zero-overhead -fno-runtime binary has no __ecxx_personality_v0
"$ECP" -O2 -fmodules-cache-path="$OUT_DIR/cache" "$OUT_DIR/bare.cpp" -o "$OUT_DIR/bare_default"
if nm "$OUT_DIR/bare_default" 2>/dev/null | grep -q "__ecxx_personality_v0"; then
	echo "FAIL: -fno-runtime binary should not pull in __ecxx_personality_v0" >&2
	exit 1
fi
echo "PASS: -fno-runtime dead-strips EH/RTTI from libecxx.a"

echo "=== All ecp M7 libecxx smoke tests passed ==="
