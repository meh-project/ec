#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SERVER="$ROOT/test-suite/redis/src/redis-server"
CLI="$ROOT/test-suite/redis/src/redis-cli"
PORT=16379
TMPDIR="$(mktemp -d /tmp/ec-redis-smoke.XXXXXX)"
SERVER_PID=""

cleanup() {
	if [ -n "$SERVER_PID" ] && kill -0 "$SERVER_PID" 2>/dev/null; then
		"$CLI" -p "$PORT" SHUTDOWN NOSAVE >/dev/null 2>&1 || kill "$SERVER_PID" 2>/dev/null || true
		wait "$SERVER_PID" 2>/dev/null || true
	fi
	rm -rf "$TMPDIR"
}
trap cleanup EXIT

start_server() {
	"$SERVER" --port "$PORT" --bind 127.0.0.1 --dir "$TMPDIR" --dbfilename dump.rdb \
		--save "" --appendonly no --daemonize no --loglevel warning >"$TMPDIR/server.log" 2>&1 &
	SERVER_PID=$!
	for _ in $(seq 1 50); do
		if "$CLI" -p "$PORT" PING 2>/dev/null | grep -qx "PONG"; then
			return 0
		fi
		sleep 0.1
	done
	echo "FAIL: redis-server did not become ready"
	cat "$TMPDIR/server.log"
	exit 1
}

assert_eq() {
	local desc="$1" got="$2" want="$3"
	if [ "$got" != "$want" ]; then
		echo "FAIL [$desc]: got '$got', want '$want'"
		exit 1
	fi
	echo "PASS [$desc]: $got"
}

echo "=== Starting redis-server on 127.0.0.1:$PORT ==="
start_server

# 1. Strings & counters
assert_eq "PING" "$("$CLI" -p "$PORT" PING)" "PONG"
assert_eq "SET" "$("$CLI" -p "$PORT" SET greeting "hello ec")" "OK"
assert_eq "GET" "$("$CLI" -p "$PORT" GET greeting)" "hello ec"
assert_eq "INCR" "$("$CLI" -p "$PORT" INCR counter)" "1"
assert_eq "INCRBY" "$("$CLI" -p "$PORT" INCRBY counter 41)" "42"
assert_eq "DECR" "$("$CLI" -p "$PORT" DECR counter)" "41"

# 2. Lists
assert_eq "RPUSH" "$("$CLI" -p "$PORT" RPUSH mylist a b c)" "3"
assert_eq "LPUSH" "$("$CLI" -p "$PORT" LPUSH mylist z)" "4"
assert_eq "LRANGE" "$("$CLI" -p "$PORT" --raw LRANGE mylist 0 -1 | tr '\n' ',')" "z,a,b,c,"
assert_eq "LPOP" "$("$CLI" -p "$PORT" LPOP mylist)" "z"

# 3. Hashes (listpack packed byte layouts)
assert_eq "HSET" "$("$CLI" -p "$PORT" HSET myhash f1 v1 f2 v2 f3 12345)" "3"
assert_eq "HGET f2" "$("$CLI" -p "$PORT" HGET myhash f2)" "v2"
assert_eq "HGET f3" "$("$CLI" -p "$PORT" HGET myhash f3)" "12345"

# 4. Sets
assert_eq "SADD s1" "$("$CLI" -p "$PORT" SADD s1 a b c)" "3"
assert_eq "SADD s2" "$("$CLI" -p "$PORT" SADD s2 b c d)" "3"
assert_eq "SINTER" "$("$CLI" -p "$PORT" --raw SINTER s1 s2 | sort | tr '\n' ',')" "b,c,"

# 5. Sorted Sets (skiplists, listpack packed byte layouts, double score comparisons)
assert_eq "ZADD" "$("$CLI" -p "$PORT" ZADD myzset 3.25 gamma -0.5 neg 1.5 alpha 2.75 beta)" "4"
assert_eq "ZRANGE" "$("$CLI" -p "$PORT" --raw ZRANGE myzset 0 -1 | tr '\n' ',')" "neg,alpha,beta,gamma,"
assert_eq "ZSCORE beta" "$("$CLI" -p "$PORT" ZSCORE myzset beta)" "2.75"
# Also insert >128 members to force skiplist conversion
for i in $(seq 1 140); do
	"$CLI" -p "$PORT" ZADD bigzset "$i.5" "item_$i" >/dev/null
done
assert_eq "ZCARD bigzset (skiplist)" "$("$CLI" -p "$PORT" ZCARD bigzset)" "140"
assert_eq "ZRANGE bigzset 0 2" "$("$CLI" -p "$PORT" --raw ZRANGE bigzset 0 2 | tr '\n' ',')" "item_1,item_2,item_3,"

# 6. Bitmaps & HyperLogLog
"$CLI" -p "$PORT" SETBIT mybits 7 1 >/dev/null
"$CLI" -p "$PORT" SETBIT mybits 100 1 >/dev/null
assert_eq "BITCOUNT" "$("$CLI" -p "$PORT" BITCOUNT mybits)" "2"
"$CLI" -p "$PORT" PFADD myhll a b c d e f >/dev/null
assert_eq "PFCOUNT" "$("$CLI" -p "$PORT" PFCOUNT myhll)" "6"

# 7. Embedded Lua 5.1 + C/RESP bridge + cjson
assert_eq "EVAL INCR 1" "$("$CLI" -p "$PORT" EVAL "return redis.call('INCR', KEYS[1])" 1 k)" "1"
assert_eq "EVAL INCR 2" "$("$CLI" -p "$PORT" EVAL "return redis.call('INCR', KEYS[1])" 1 k)" "2"
assert_eq "EVAL cjson" "$("$CLI" -p "$PORT" EVAL 'return cjson.encode({n=tonumber(redis.call("GET", KEYS[1]))})' 1 k)" '{"n":2}'

# 8. SAVE (synchronous RDB serialisation + CRC64)
assert_eq "SAVE" "$("$CLI" -p "$PORT" SAVE)" "OK"
test -s "$TMPDIR/dump.rdb"
echo "PASS [SAVE dump.rdb]: $(wc -c < "$TMPDIR/dump.rdb" | tr -d ' ') bytes"

# 9. BGSAVE (fork + child RDB serialisation + exit handling)
BGSAVE_OUT="$("$CLI" -p "$PORT" BGSAVE)"
echo "PASS [BGSAVE]: $BGSAVE_OUT"
for _ in $(seq 1 50); do
	INPROG="$("$CLI" -p "$PORT" INFO persistence | grep -a '^rdb_bgsave_in_progress:' | tr -d '\r' | cut -d: -f2)"
	if [ "$INPROG" = "0" ]; then
		break
	fi
	sleep 0.1
done
BGSTATUS="$("$CLI" -p "$PORT" INFO persistence | grep -a '^rdb_last_bgsave_status:' | tr -d '\r' | cut -d: -f2)"
assert_eq "BGSAVE status" "$BGSTATUS" "ok"

# 10. Restart server and verify RDB reload + CRC64 check
"$CLI" -p "$PORT" SHUTDOWN NOSAVE >/dev/null 2>&1 || true
wait "$SERVER_PID" 2>/dev/null || true
SERVER_PID=""

echo "=== Restarting redis-server to verify RDB reload ==="
start_server
assert_eq "Reloaded GET k" "$("$CLI" -p "$PORT" GET k)" "2"
assert_eq "Reloaded HGET myhash f2" "$("$CLI" -p "$PORT" HGET myhash f2)" "v2"
assert_eq "Reloaded ZSCORE myzset beta" "$("$CLI" -p "$PORT" ZSCORE myzset beta)" "2.75"
assert_eq "Reloaded ZCARD bigzset" "$("$CLI" -p "$PORT" ZCARD bigzset)" "140"

echo "=== ALL REDIS SMOKE TESTS PASSED ==="
