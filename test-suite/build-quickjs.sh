#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec
require_src "$SUITE_DIR/quickjs/quickjs.c" quickjs
EC="$EC" bash "$SUITE_DIR/run_quickjs.sh"
