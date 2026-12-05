#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec
require_src "$SUITE_DIR/libsodium/configure.ac" libsodium

JOBS="$(ec_jobs)"
SRC="$SUITE_DIR/libsodium"
BDIR="$SRC/build"

if [ ! -x "$SRC/configure" ]; then
	(cd "$SRC" && ./autogen.sh -s)
fi

mkdir -p "$BDIR"
if [ ! -f "$BDIR/Makefile" ]; then
	(cd "$BDIR" && CC="$EC" ../configure --disable-asm)
fi

make -C "$BDIR" -j"$JOBS"
make -C "$BDIR" -j"$JOBS" check
