#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec
require_src "$SUITE_DIR/git/git-2.48.1/Makefile" git

JOBS="$(ec_jobs)"
SRC="$SUITE_DIR/git/git-2.48.1"
make -C "$SRC" -j"$JOBS" CC="$EC" NO_GETTEXT=1 NO_TCLTK=1 git
"$SRC/git" --version
