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

# --- 2B: Pack indexing T...[I] / pack...[I], template for, std::inplace_vector ---
cat > "$OUT_DIR/cpp26_2b.cpp" << 'EOF'
#include <utility>
#include <inplace_vector>

template<size_t I, typename... Ts>
using NthType = Ts...[I];

template<size_t I, typename... Ts>
auto nth_arg(Ts... args) -> Ts...[I] {
	return args...[I];
}

template<typename... Ts>
auto last_arg(Ts... args) -> Ts...[sizeof...(Ts) - 1] {
	return args...[sizeof...(Ts) - 1];
}

struct Point { int x; int y; int z; };

int main() {
	static_assert(__cpp_pack_indexing >= 202311L, "pack indexing macro");
	static_assert(__cpp_expansion_statements >= 202502L, "expansion statements macro");

	// Pack indexing: types & values
	static_assert(sizeof(NthType<0, char, int, double>) == 1, "NthType 0");
	static_assert(sizeof(NthType<1, char, int, double>) == 4, "NthType 1");
	static_assert(sizeof(NthType<2, char, int, double>) == 8, "NthType 2");
	if (nth_arg<0>(10, 20, 30) != 10) return 1;
	if (nth_arg<1>(10, 20, 30) != 20) return 2;
	if (last_arg(1, 2, 99) != 99) return 3;

	// template for over braced-init-list (heterogeneous!)
	int sum_braced = 0;
	template for (auto v : {10, 20, 12}) {
		sum_braced += v;
	}
	if (sum_braced != 42) return 4;

	// template for over fixed array
	int arr[4] = {1, 2, 3, 4};
	int sum_arr = 0;
	template for (auto x : arr) {
		sum_arr += x;
	}
	if (sum_arr != 10) return 5;

	// template for over std::tuple (heterogeneous types!)
	std::tuple<int, long, short> tup(5, 100L, static_cast<short>(7));
	long sum_tup = 0;
	template for (auto x : tup) {
		sum_tup += static_cast<long>(x);
	}
	if (sum_tup != 112) return 6;

	// template for over struct fields
	Point pt{3, 4, 5};
	int sum_pt = 0;
	template for (auto f : pt) {
		sum_pt += f;
	}
	if (sum_pt != 12) return 7;

	// std::inplace_vector<int, 4>
	std::inplace_vector<int, 4> iv;
	if (!iv.empty() || iv.capacity() != 4) return 8;
	iv.push_back(10);
	iv.push_back(20);
	iv.emplace_back(30);
	if (iv.try_push_back(40) == nullptr) return 9;
	if (iv.try_push_back(50) != nullptr) return 10; // full!
	if (iv.size() != 4 || iv[0] != 10 || iv.back() != 40) return 11;
	iv.pop_back();
	if (iv.size() != 3 || iv.back() != 30) return 12;

	return 0;
}
EOF
"$ECP" -std=c++26 "$OUT_DIR/cpp26_2b.cpp" -o "$OUT_DIR/cpp26_2b" && "$OUT_DIR/cpp26_2b"
echo "PASS: 2B pack indexing (T...[I], pack...[I]), template for, std::inplace_vector"

# --- 2C: C++26 Contracts (P2900: pre, post, contract_assert, -fcontracts=*) ---
cat > "$OUT_DIR/cpp26_2c.cpp" << 'EOF'
#include <contracts>

static int g_violations = 0;
static int g_eval_count = 0;

void my_handler(const char*, long, const char*, const char*) {
	g_violations += 1;
}

int side_val(int v) {
	g_eval_count += 1;
	return v;
}

int multi_return(int x)
	post (r : r > 0)
{
	if (x == 1) return side_val(10);
	if (x == 2) return side_val(-5);
	return side_val(20);
}

int safe_div(int a, int b)
	pre (b != 0)
	post (r : r * b <= a)
{
	contract_assert (a >= 0);
	return a / b;
}

int broken_post(int x)
	post (r : r > 0)
{
	return -x;
}

int main() {
	static_assert(__cpp_contracts >= 202502L, "contracts macro");
	if (safe_div(20, 4) != 5) return 1;
	if (multi_return(1) != 10 || g_eval_count != 1) return 3;
	if (multi_return(3) != 20 || g_eval_count != 2) return 4;

#ifdef TEST_OBSERVE
	std::contracts::set_violation_handler(my_handler);
	int v1 = safe_div(-10, 2); // violates contract_assert (a >= 0)
	int v2 = broken_post(5);   // violates post (r : r > 0)
	int v3 = multi_return(2);  // early return violates post (r : r > 0), evaluated once!
	(void)v1; (void)v2; (void)v3;
	if (g_violations != 3) return 2;
	if (g_eval_count != 3) return 5;
#elif defined(TEST_IGNORE)
	int v1 = safe_div(-10, 2);
	int v2 = broken_post(5);
	(void)v1; (void)v2;
#elif defined(TEST_VIOLATE)
	int v1 = broken_post(5);
	(void)v1;
#endif
	return 0;
}
EOF
"$ECP" -std=c++26 -fcontracts=enforce "$OUT_DIR/cpp26_2c.cpp" -o "$OUT_DIR/c26_ok" && "$OUT_DIR/c26_ok"
"$ECP" -std=c++26 -fcontracts=ignore -DTEST_IGNORE "$OUT_DIR/cpp26_2c.cpp" -o "$OUT_DIR/c26_ign" && "$OUT_DIR/c26_ign"
"$ECP" -std=c++26 -fcontracts=observe -DTEST_OBSERVE "$OUT_DIR/cpp26_2c.cpp" -o "$OUT_DIR/c26_obs" && "$OUT_DIR/c26_obs"
"$ECP" -std=c++26 -fcontracts=enforce -DTEST_VIOLATE "$OUT_DIR/cpp26_2c.cpp" -o "$OUT_DIR/c26_enf"
if "$OUT_DIR/c26_enf" 2>"$OUT_DIR/c26_enf.err"; then
	echo "FAIL: -fcontracts=enforce should abort on violated postcondition" >&2
	exit 1
fi
grep -q "contract violation (post)" "$OUT_DIR/c26_enf.err"
"$ECP" -std=c++26 -fcontracts=quick_enforce -DTEST_VIOLATE "$OUT_DIR/cpp26_2c.cpp" -o "$OUT_DIR/c26_qenf"
if "$OUT_DIR/c26_qenf" 2>/dev/null; then
	echo "FAIL: -fcontracts=quick_enforce should abort on violated postcondition" >&2
	exit 1
fi
echo "PASS: 2C C++26 Contracts (pre, post(r : ...), contract_assert, ignore/observe/enforce/quick_enforce)"

# Negative test: mutating parameter inside contract predicate must fail
cat > "$OUT_DIR/bad_const_pre.cpp" << 'EOF'
int f(int x) pre (++x > 0) { return x; }
int main() { return f(1); }
EOF
if "$ECP" -std=c++26 "$OUT_DIR/bad_const_pre.cpp" -o "$OUT_DIR/bad_cp" 2>/dev/null; then
	echo "FAIL: mutating parameter in pre() should fail to compile" >&2
	exit 1
fi
echo "PASS: 2C enforces const parameters inside contract predicates"

# BMI v5 round-trip for contract-bearing module interface
cat > "$OUT_DIR/m_contract.cppm" << 'EOF'
export module m_contract;
export template<typename T>
T checked_inc(T x) pre (x >= 0) post (r : r > x) {
	return x + 1;
}
EOF
cat > "$OUT_DIR/use_contract.cpp" << 'EOF'
import m_contract;
int main() {
	return checked_inc(41) == 42 ? 0 : 1;
}
EOF
"$ECP" -std=c++26 -fcontracts=enforce -fmodules-cache-path="$OUT_DIR/bmi_c" "$OUT_DIR/m_contract.cppm" "$OUT_DIR/use_contract.cpp" -o "$OUT_DIR/use_contract_bin"
"$OUT_DIR/use_contract_bin"
echo "PASS: 2C .bmi v5 round-trip for contract-bearing exported template"

echo "=== All ecp C++26 tests passed ==="
