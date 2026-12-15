#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ECP="$ROOT/ecp"
SRC="$ROOT/test-suite/cpp_m1"

if [ ! -x "$ECP" ]; then
	echo "error: $ECP not found; run 'mehc build .' first" >&2
	exit 1
fi

TMP="$(mktemp -d /tmp/ecp-m1-XXXXXX)"
trap 'rm -rf "$TMP"' EXIT

EXPECTED="ecp M1 start
ctor:1
ctor:2
a=1
b=7
dtor:2
dtor:1
ctor:10
dtor:10
ctor:11
dtor:11
ctor:12
dtor:12
ctor:100
ctor:101
dtor:101
dtor:100
early=21
ref=42
live=0
dtors=7
ecp M1 pass"

for OPT in -O0 -O2; do
	echo "==> Testing ecp M1 3-module build ($OPT)"
	OUT="$TMP/run_${OPT#-}"
	mkdir -p "$OUT"

	"$ECP" "$OPT" -c "$SRC/std.cppm" -o "$OUT/std.o"
	test -f "$OUT/std.bmi"

	"$ECP" "$OPT" -c "$SRC/counter.cppm" -fprebuilt-module-path="$OUT" -o "$OUT/counter.o"
	test -f "$OUT/counter.bmi"

	"$ECP" "$OPT" -c "$SRC/main.cpp" -fprebuilt-module-path="$OUT" -o "$OUT/main.o"

	"$ECP" "$OPT" "$OUT/std.o" "$OUT/counter.o" "$OUT/main.o" -o "$OUT/m1_app"

	ACTUAL="$("$OUT/m1_app")"
	if [ "$ACTUAL" != "$EXPECTED" ]; then
		echo "FAIL ($OPT): output mismatch"
		echo "--- expected ---"
		printf '%s\n' "$EXPECTED"
		echo "--- actual ---"
		printf '%s\n' "$ACTUAL"
		exit 1
	fi
	echo "PASS ($OPT): exact RAII trace and exit code 0"
done

echo "==> Checking Itanium C++20/26 module mangling in counter.o"
nm "$TMP/run_O2/counter.o" | grep -q '_ZNW7counter7CounterC1Eii'
nm "$TMP/run_O2/counter.o" | grep -q '_ZNW7counter7CounterC2Eii'
nm "$TMP/run_O2/counter.o" | grep -q '_ZNW7counter7CounterD1Ev'
nm "$TMP/run_O2/counter.o" | grep -q '_ZNW7counter7CounterD2Ev'
echo "PASS: Itanium module mangling and C1/C2/D1/D2 aliases verified"

echo "==> Cross-target -c object + BMI checks (x86_64-linux-musl, aarch64-linux-musl)"
for TRIPLE in x86_64-linux-musl aarch64-linux-musl; do
	COUT="$TMP/cross_$TRIPLE"
	mkdir -p "$COUT"
	"$ECP" --target="$TRIPLE" -O2 -c "$SRC/std.cppm" -o "$COUT/std.o"
	"$ECP" --target="$TRIPLE" -O2 -c "$SRC/counter.cppm" -fprebuilt-module-path="$COUT" -o "$COUT/counter.o"
	"$ECP" --target="$TRIPLE" -O2 -c "$SRC/main.cpp" -fprebuilt-module-path="$COUT" -o "$COUT/main.o"
	echo "PASS: cross-compiled 3 modules for $TRIPLE"
done

echo "ALL ECP M1 SMOKE TESTS PASSED"
