#!/bin/sh
set -e
EC="${EC:-./ec}"
LDIR="test-suite/lua/src"
OUT="/tmp/ec_lua_suite"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT

for f in "$LDIR"/*.c; do
	base=$(basename "$f" .c)
	[ "$base" = "luac" ] && continue
	"$EC" $ECFLAGS -c -I"$LDIR" -o "$OUT/$base.o" "$f"
done

"$EC" $ECFLAGS -o "$OUT/lua" "$OUT"/*.o
"$OUT/lua" test-suite/lua_smoke.lua
