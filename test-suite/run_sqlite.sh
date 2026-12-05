#!/bin/sh
set -e
EC="${EC:-./ec}"
SDIR="test-suite/sqlite"
OUT="/tmp/ec_sqlite_suite"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT

SQLITE_DEFS="-DTARGET_CPU_ARM64=1 -DTARGET_OS_OSX=1 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION"

"$EC" $ECFLAGS -c $SQLITE_DEFS -I"$SDIR" -o "$OUT/sqlite3.o" "$SDIR/sqlite3.c"
"$EC" $ECFLAGS -c -I"$SDIR" -o "$OUT/sqlite_smoke.o" test-suite/sqlite_smoke.c
"$EC" $ECFLAGS -o "$OUT/sqlite_smoke" "$OUT/sqlite_smoke.o" "$OUT/sqlite3.o"
"$OUT/sqlite_smoke"
