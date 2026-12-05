#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec
require_src "$SUITE_DIR/cpython/configure" cpython

JOBS="$(ec_jobs)"
BDIR="$SUITE_DIR/cpython/build-o0"
mkdir -p "$BDIR"

if [ ! -f "$BDIR/Makefile" ]; then
	(
		cd "$BDIR"
		../configure \
			CC="$EC" \
			CFLAGS="-O0 -g -D_Py_TYPEOF=__typeof__" \
			--without-ensurepip \
			--disable-test-modules
	)
fi

make -C "$BDIR" -j"$JOBS"
PYBIN="$BDIR/python.exe"
[ -x "$PYBIN" ] || PYBIN="$BDIR/python"
bash "$SUITE_DIR/run_cpython.sh" "$PYBIN"
