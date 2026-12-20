#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ECP="$ROOT/ecp"
DIR="$ROOT/test-suite/cpp_m8"

BOOST_INC=""
for cand in /opt/homebrew/include /usr/local/include /usr/include; do
	if [ -f "$cand/boost/version.hpp" ]; then
		BOOST_INC="$cand"
		break
	fi
done

if [ -z "$BOOST_INC" ]; then
	echo "SKIP: Boost headers not found (checked /opt/homebrew/include, /usr/local/include, /usr/include)"
	exit 0
fi

if [ ! -x "$ECP" ]; then
	(cd "$ROOT" && mehc build -o ec main.meh && ln -sf ec ecp)
fi

TMPDIR_M8="$(mktemp -d /tmp/ecp_m8_boost.XXXXXX)"
trap 'rm -rf "$TMPDIR_M8"' EXIT

run_level() {
	local name="$1"
	local src="$2"
	local extra_flags="$3"
	local expected="$4"
	local mode="$5"
	local bin="$TMPDIR_M8/$name"

	# shellcheck disable=SC2086
	"$ECP" -O2 $extra_flags -I"$BOOST_INC" "$src" -o "$bin"
	local out
	out="$("$bin")"
	if [ "$mode" = "prefix" ]; then
		case "$out" in
			"$expected"*) ;;
			*)
				echo "FAIL $name: got '$out', expected prefix '$expected'"
				exit 1
				;;
		esac
	else
		if [ "$out" != "$expected" ]; then
			echo "FAIL $name: got '$out', expected '$expected'"
			exit 1
		fi
	fi
	echo "PASS $name: $out"
}

run_level boost_l1 "$DIR/boost_l1.cpp" "" "boost L1 ok version=" prefix
run_level boost_l2 "$DIR/boost_l2.cpp" "" "boost L2 ok size=4 total=142" exact
run_level boost_l3 "$DIR/boost_l3.cpp" "-fruntime" "boost L3 ok clamp=17 even=1 fnv1a=470071850ea02eb8" exact
run_level boost_l4 "$DIR/boost_l4.cpp" "-fruntime" "boost L4 ok crc=cbf43926 rev=78563412 var=82" exact

echo "All Boost M8 tests passed."
