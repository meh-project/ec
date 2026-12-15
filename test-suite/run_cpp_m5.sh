#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ECP="${ROOT}/ecp"
OUT="$(mktemp -d /tmp/ecp_m5_XXXXXX)"
trap 'rm -rf "$OUT"' EXIT

echo "=== ecp M5 smoke suite ==="

# 1. -E preprocess-only check
"$ECP" -E -DM5_TAG=77 "$ROOT/test-suite/cpp_m5/m5_main.cpp" > "$OUT/m5_main.ii"
grep -q "77" "$OUT/m5_main.ii"
echo "PASS: -E preprocess-only"

# 2. Build & run at -O0
"$ECP" -O0 -fprebuilt-module-path="$OUT" -c "$ROOT/test-suite/cpp_m5/m5_gmf.cppm" -o "$OUT/m5_gmf.o"
"$ECP" -O0 -DM5_TAG=77 -fprebuilt-module-path="$OUT" "$ROOT/test-suite/cpp_m5/m5_main.cpp" "$OUT/m5_gmf.o" -o "$OUT/m5_main_o0"
out0="$("$OUT/m5_main_o0")"
echo "m5_main (-O0): $out0"
test "$out0" = "ecp M5 ok=true tag=77 sum=100"
echo "PASS: m5_main (-O0)"

# 3. Build & run at -O2
"$ECP" -O2 -fprebuilt-module-path="$OUT" -c "$ROOT/test-suite/cpp_m5/m5_gmf.cppm" -o "$OUT/m5_gmf_o2.o"
"$ECP" -O2 -DM5_TAG=77 -fprebuilt-module-path="$OUT" "$ROOT/test-suite/cpp_m5/m5_main.cpp" "$OUT/m5_gmf_o2.o" -o "$OUT/m5_main_o2"
out2="$("$OUT/m5_main_o2")"
echo "m5_main (-O2): $out2"
test "$out2" = "ecp M5 ok=true tag=77 sum=100"
echo "PASS: m5_main (-O2)"

# 4. Negative test: goto jumping over non-trivial local must be rejected
if "$ECP" -c "$ROOT/test-suite/cpp_m5/m5_goto_bad.cpp" -o "$OUT/m5_goto_bad.o" 2>"$OUT/bad.err"; then
	echo "FAIL: m5_goto_bad.cpp unexpectedly compiled!"
	exit 1
fi
grep -qi "goto" "$OUT/bad.err"
echo "PASS: goto over non-trivial variable rejected"

# 5. Third-party-style gauntlet (fmt / nlohmann::json / Catch2 v2 under -fno-runtime)
"$ECP" -O2 -I"$ROOT/test-suite/cpp_m5/gauntlet" "$ROOT/test-suite/cpp_m5/gauntlet/gauntlet_main.cpp" -o "$OUT/gauntlet_main"
gout="$("$OUT/gauntlet_main")"
echo "gauntlet (-O2): $gout"
test "$gout" = "gauntlet passed=14 failed=0"
echo "PASS: third-party-style gauntlet (fmt / nlohmann::json / Catch2 v2)"

# 6. Cross-target -c checks
"$ECP" --target=x86_64-linux-musl -fprebuilt-module-path="$OUT" -c "$ROOT/test-suite/cpp_m5/m5_gmf.cppm" -o "$OUT/m5_gmf_amd64.o"
"$ECP" --target=x86_64-linux-musl -DM5_TAG=77 -fprebuilt-module-path="$OUT" -c "$ROOT/test-suite/cpp_m5/m5_main.cpp" -o "$OUT/m5_main_amd64.o"
echo "PASS: cross-target -c x86_64-linux-musl"

"$ECP" --target=aarch64-linux-musl -fprebuilt-module-path="$OUT" -c "$ROOT/test-suite/cpp_m5/m5_gmf.cppm" -o "$OUT/m5_gmf_arm64.o"
"$ECP" --target=aarch64-linux-musl -DM5_TAG=77 -fprebuilt-module-path="$OUT" -c "$ROOT/test-suite/cpp_m5/m5_main.cpp" -o "$OUT/m5_main_arm64.o"
echo "PASS: cross-target -c aarch64-linux-musl"

echo "=== All ecp M5 smoke tests passed ==="
