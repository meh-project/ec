#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ECP="$ROOT/ecp"
OUT_DIR="$(mktemp -d /tmp/ecp_cpp26_XXXXXX)"
trap 'rm -rf "$OUT_DIR"' EXIT

echo "=== ecp C++26 test suite ==="

# --- 2A: Placeholder _, = delete("reason"), static_assert user msg, structured bindings in conditions ---
cat > "$OUT_DIR/cpp26_2a.cpp" << 'EOF'
#include <string_view>

static int g_dtors = 0;
struct Guard {
	int id;
	Guard(int i) : id(i) {}
	~Guard() { g_dtors += id; }
};

struct Pair {
	int a;
	int b;
	explicit operator bool() const { return a != 0; }
};

struct Triple { int x; int y; int z; };

void legacy_api(int) = delete("use modern_api() instead");

struct MsgObj {
	const char* text;
	constexpr MsgObj(const char* t) : text(t) {}
	constexpr const char* data() const { return text; }
	constexpr unsigned long size() const { return 4; }
};

static_assert(sizeof(int) == 4, MsgObj("int4"));
static_assert(true, std::string_view("ok message"));

Pair make_pair(int a, int b) { return Pair{a, b}; }

int main() {
	static_assert(__cplusplus == 202602L, "c++26");
	static_assert(__cpp_placeholder_variables >= 202306L, "placeholder macro");
	static_assert(__cpp_deleted_function >= 202403L, "deleted fn macro");
	static_assert(__cpp_static_assert >= 202306L, "static_assert macro");
	static_assert(__cpp_structured_bindings >= 202403L, "sb macro");

	// Multiple placeholder _ locals with RAII destructors
	{
		Guard _(10);
		Guard _(20);
		int _ = 1;
		int _ = 2;
	}
	if (g_dtors != 30) return 1;

	// Single _ is still readable
	{
		int _ = 77;
		if (_ != 77) return 2;
	}

	// Structured bindings with multiple _
	Triple t{1, 42, 3};
	auto [_, mid, _] = t;
	if (mid != 42) return 3;

	// Structured bindings in if condition
	int got = 0;
	if (auto [flag, val] = make_pair(1, 55)) {
		got = flag + val;
	}
	if (got != 56) return 4;
	if (auto [flag2, val2] = make_pair(0, 99)) {
		return 5;
	}

	return 0;
}
EOF
"$ECP" -std=c++26 "$OUT_DIR/cpp26_2a.cpp" -o "$OUT_DIR/cpp26_2a" && "$OUT_DIR/cpp26_2a"
echo "PASS: 2A placeholder _, = delete(reason), user static_assert msg, structured bindings in if"

# Negative test: reading ambiguous placeholder _ must fail
cat > "$OUT_DIR/bad_ph.cpp" << 'EOF'
int main() {
	int _ = 1;
	int _ = 2;
	return _;
}
EOF
if "$ECP" -std=c++26 "$OUT_DIR/bad_ph.cpp" -o "$OUT_DIR/bad_ph" 2>"$OUT_DIR/bad_ph.err"; then
	echo "FAIL: ambiguous placeholder _ should fail" >&2
	exit 1
fi
grep -q "ambiguous" "$OUT_DIR/bad_ph.err"
echo "PASS: 2A rejects ambiguous read of placeholder _"

# Negative test: calling = delete("reason") prints the custom reason
cat > "$OUT_DIR/bad_del.cpp" << 'EOF'
void old_fn(int) = delete("use new_fn instead");
int main() { old_fn(1); return 0; }
EOF
if "$ECP" -std=c++26 "$OUT_DIR/bad_del.cpp" -o "$OUT_DIR/bad_del" 2>"$OUT_DIR/bad_del.err"; then
	echo "FAIL: deleted function call should fail" >&2
	exit 1
fi
grep -q "use new_fn instead" "$OUT_DIR/bad_del.err"
echo "PASS: 2A emits custom = delete(\"reason\") message"

# Negative test: failing static_assert with user message object prints the message
cat > "$OUT_DIR/bad_sa.cpp" << 'EOF'
struct Msg { const char* s; constexpr Msg(const char* p) : s(p) {} };
static_assert(false, Msg("custom-sa-reason"));
int main() { return 0; }
EOF
if "$ECP" -std=c++26 "$OUT_DIR/bad_sa.cpp" -o "$OUT_DIR/bad_sa" 2>"$OUT_DIR/bad_sa.err"; then
	echo "FAIL: failing static_assert should fail" >&2
	exit 1
fi
grep -q "custom-sa-reason" "$OUT_DIR/bad_sa.err"
echo "PASS: 2A emits user-generated static_assert message"

echo "=== All ecp C++26 tests passed ==="
