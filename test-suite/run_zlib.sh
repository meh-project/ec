#!/bin/sh
set -e
EC="${EC:-./ec}"
ZDIR="test-suite/zlib"
OUT="/tmp/ec_zlib_suite"
mkdir -p "$OUT/solo" "$OUT/hosted"
trap 'rm -rf "$OUT"' EXIT

SRCS="adler32.c compress.c crc32.c deflate.c infback.c inffast.c inflate.c inftrees.c trees.c uncompr.c zutil.c"

for f in $SRCS; do
	"$EC" -c -DZ_SOLO -I"$ZDIR" -o "$OUT/solo/${f%.c}.o" "$ZDIR/$f"
done
"$EC" -DZ_SOLO -I"$ZDIR" -o "$OUT/solo/zlib_smoke" test-suite/zlib_smoke.c "$OUT/solo"/*.o
"$OUT/solo/zlib_smoke"

for f in $SRCS; do
	"$EC" -c -I"$ZDIR" -o "$OUT/hosted/${f%.c}.o" "$ZDIR/$f"
done
"$EC" -I"$ZDIR" -o "$OUT/hosted/zlib_hosted_smoke" test-suite/zlib_hosted_smoke.c "$OUT/hosted"/*.o
"$OUT/hosted/zlib_hosted_smoke"
