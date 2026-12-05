#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec
require_src "$SUITE_DIR/sqlite/sqlite3.c" sqlite
cd "$REPO_ROOT"
EC="$EC" sh "$SUITE_DIR/run_sqlite.sh"
