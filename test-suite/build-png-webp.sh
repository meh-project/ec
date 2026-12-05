#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec
require_src "$SUITE_DIR/zlib/deflate.c" zlib
require_src "$SUITE_DIR/libpng/png.c" libpng
require_src "$SUITE_DIR/libwebp/src/dec/webp_dec.c" libwebp
cd "$REPO_ROOT"
EC="$EC" sh "$SUITE_DIR/run_png_webp.sh"
