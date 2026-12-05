#!/usr/bin/env bash
set -euo pipefail

source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec

QJS="$SUITE_DIR/quickjs"
require_src "$QJS/quickjs.c" quickjs
OUT="/tmp/ec_qjs_test"
ECFLAGS="${ECFLAGS:-}"

rm -rf "$OUT"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT

CFLAGS=(-DCONFIG_VERSION=\"2026-06-04\" -DTARGET_CPU_ARM64=1 -DTARGET_OS_OSX=1 -I "$QJS")
if [ -n "$ECFLAGS" ]; then
	# shellcheck disable=SC2206
	CFLAGS+=($ECFLAGS)
fi

OBJS=()
for f in cutils.c dtoa.c libunicode.c libregexp.c quickjs.c; do
	"$EC" -c "${CFLAGS[@]}" -o "$OUT/${f%.c}.o" "$QJS/$f"
	OBJS+=("$OUT/${f%.c}.o")
done

"$EC" -c "${CFLAGS[@]}" -o "$OUT/quickjs_smoke.o" "$SUITE_DIR/quickjs_smoke.c"
"$EC" -o "$OUT/quickjs_smoke" "$OUT/quickjs_smoke.o" "${OBJS[@]}" -lm -lpthread
"$OUT/quickjs_smoke"
