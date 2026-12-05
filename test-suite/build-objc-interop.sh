#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec

if [ "$(uname -s)" != "Darwin" ]; then
	echo "SKIP: Objective-C interop test requires macOS"
	exit 0
fi

OUT="$(mktemp -d /tmp/ec_objc_interop.XXXXXX)"
trap 'rm -rf "$OUT"' EXIT

clang -c -fobjc-arc "$SUITE_DIR/objc_interop_helper.m" -o "$OUT/helper.o"
"$EC" ${ECFLAGS:-} -c "$SUITE_DIR/objc_interop_main.c" -o "$OUT/main.o"
"$EC" ${ECFLAGS:-} -o "$OUT/objc_interop" "$OUT/main.o" "$OUT/helper.o" -framework Foundation -lobjc
"$OUT/objc_interop"
