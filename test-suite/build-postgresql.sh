#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec
require_src "$SUITE_DIR/postgresql/configure" postgresql

JOBS="$(ec_jobs)"
SRC="$SUITE_DIR/postgresql"
BDIR="$SRC/build"
PREFIX="$SRC/install"
mkdir -p "$BDIR"

if [ ! -f "$BDIR/GNUmakefile" ]; then
	(
		cd "$BDIR"
		../configure \
			--prefix="$PREFIX" \
			--without-icu \
			--without-readline \
			CC="$EC" \
			LDFLAGS="" \
			CPPFLAGS=""
	)
fi

make -C "$BDIR" -j"$JOBS"
