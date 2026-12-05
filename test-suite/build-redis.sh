#!/usr/bin/env bash
set -euo pipefail
source "$(cd "$(dirname "$0")" && pwd)/common.sh"
resolve_ec
require_src "$SUITE_DIR/redis/src/server.c" redis

JOBS="$(ec_jobs)"
make -C "$SUITE_DIR/redis" -j"$JOBS" CC="$EC" MALLOC=libc USE_SYSTEMD=no redis-server redis-cli
bash "$SUITE_DIR/run_redis.sh"
