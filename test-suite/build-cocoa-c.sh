#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec

if [ "$(uname -s)" != "Darwin" ]; then
	echo "SKIP: Cocoa from C test requires macOS"
	exit 0
fi

OUT="$(mktemp -d /tmp/ec_cocoa_c.XXXXXX)"
trap 'rm -rf "$OUT"' EXIT

"$EC" ${ECFLAGS:-} -o "$OUT/cocoa_c_smoke" "$SUITE_DIR/cocoa_c_smoke.c" \
	-framework Foundation -framework AppKit -lobjc
"$OUT/cocoa_c_smoke"
