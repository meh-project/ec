#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec
require_src "$SUITE_DIR/ffmpeg/src/configure" ffmpeg

JOBS="$(ec_jobs)"
SRC="$SUITE_DIR/ffmpeg/src"
BDIR="$SUITE_DIR/ffmpeg/build"
mkdir -p "$BDIR"

if [ ! -f "$BDIR/ffbuild/config.mak" ]; then
	(
		cd "$BDIR"
		"$SRC/configure" \
			--cc="$EC" \
			--as=clang \
			--extra-cflags=-O \
			--disable-doc \
			--disable-autodetect \
			--enable-zlib \
			--enable-pthreads
	)
fi

make -C "$BDIR" -j"$JOBS"
"$BDIR/ffmpeg" -version | head -n 3
