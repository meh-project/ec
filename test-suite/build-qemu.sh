#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec
require_src "$SUITE_DIR/qemu/qemu-9.2.2/configure" qemu

JOBS="$(ec_jobs)"
QDIR="$SUITE_DIR/qemu"
SRC="$QDIR/qemu-9.2.2"
BDIR="$QDIR/build"
WRAPPER="$QDIR/ec-meson-cc.sh"
chmod +x "$WRAPPER"

PYBIN=""
if [ -x "$QDIR/venv/bin/python3" ]; then
	PYBIN="$QDIR/venv/bin/python3"
else
	PYBIN="$(command -v python3)"
fi

mkdir -p "$BDIR"
if [ ! -f "$BDIR/build.ninja" ]; then
	(
		cd "$BDIR"
		EC="$EC" "$SRC/configure" \
			--target-list=aarch64-softmmu \
			--cc="$WRAPPER" \
			--python="$PYBIN" \
			--disable-docs \
			--disable-cocoa
	)
fi

EC="$EC" ninja -C "$BDIR" -j"$JOBS" qemu-system-aarch64
"$BDIR/qemu-system-aarch64" --version
