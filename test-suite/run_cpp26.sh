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

# 2D: C++26 Static Reflection (P2996)
cat > "$OUT_DIR/cpp26_2d.cpp" << 'EOF'
#include <meta>
#include <string_view>

static_assert(__cpp_reflection >= 202506L);

// Test P2996 maximal-munch exception: `[::` must lex as `[` then `::`, NOT `[:`!
constexpr int GlobalIdx = 1;

struct Point {
	int x;
	int y;
	int z;
};

enum class Color {
	Red = 1,
	Green = 2,
	Blue = 3
};

static_assert(^^int == ^^int);
static_assert(^^int != ^^long);
static_assert(std::meta::is_type(^^Point));
static_assert(std::meta::is_class_type(^^Point));
static_assert(!std::meta::is_enum_type(^^Point));
static_assert(std::meta::is_enum_type(^^Color));
static_assert(std::meta::is_integral_type(^^int));
static_assert(std::meta::is_const(^^const int));
static_assert(std::meta::is_pointer_type(^^int*));
static_assert(std::meta::size_of(^^Point) == 12);
static_assert(std::meta::align_of(^^Point) == 4);
static_assert(std::meta::offset_of(^^Point::x) == 0);
static_assert(std::meta::offset_of(^^Point::y) == 4);
static_assert(std::meta::offset_of(^^Point::z) == 8);
static_assert(std::meta::is_nonstatic_data_member(^^Point::y));
static_assert(std::meta::type_of(^^Point::x) == ^^int);
static_assert(std::meta::is_enumerator(^^Color::Green));

template<typename T>
typename [: ^^T :] splice_id(typename [: ^^T :] v) {
	return v;
}

template<typename T>
int sum_fields(const T& obj) {
	int total = 0;
	template for (constexpr auto m : std::meta::nonstatic_data_members_of(^^T)) {
		typename [: std::meta::type_of(m) :] val = obj.[: m :];
		total += val;
	}
	return total;
}

template<typename E>
std::string_view enum_to_string(E val) {
	template for (constexpr auto e : std::meta::enumerators_of(^^E)) {
		if (val == [: e :]) {
			return std::meta::identifier_of(e);
		}
	}
	return "unknown";
}

int main() {
	// Maximal-munch `[::` check
	int arr[3] = {10, 20, 30};
	if (arr[::GlobalIdx] != 20) return 1;

	// Non-dependent type splice
	[: ^^int :] a = 7;
	if (a != 7) return 2;

	// Dependent type splice
	if (splice_id<int>(42) != 42) return 3;

	// Generic struct member reflection & member splice
	Point p{10, 20, 30};
	if (sum_fields(p) != 60) return 4;

	// Direct member splice & field identifier_of
	if (p.[: ^^Point::y :] != 20) return 5;
	if (std::meta::identifier_of(^^Point::z) != "z") return 6;

	// Enum-to-string via enumerators_of + template for + [: e :]
	if (enum_to_string(Color::Red) != "Red") return 7;
	if (enum_to_string(Color::Green) != "Green") return 8;
	if (enum_to_string(Color::Blue) != "Blue") return 9;

	// info_range .size() / [i]
	constexpr auto ms = std::meta::nonstatic_data_members_of(^^Point);
	static_assert(ms.size() == 3);
	static_assert(std::meta::offset_of(ms[2]) == 8);

	return 0;
}
EOF
"$ECP" -std=c++26 "$OUT_DIR/cpp26_2d.cpp" -o "$OUT_DIR/c26_2d"
"$OUT_DIR/c26_2d"
echo "PASS: 2D C++26 Static Reflection P2996 (^^, [: :], obj.[: :], enumerators_of, nonstatic_data_members_of, [:: trap)"

# ---------------------------------------------------------------------------
# Edge-case regression tests: Contracts struct/ref post & predText, Reflection
# BMI round-trip & info_range helpers, deducing-this ranking & free-func check,
# template-for single eval, OOB pack index, constexpr/consteval static_assert msg
# ---------------------------------------------------------------------------
cat > "$OUT_DIR/edge_ok.cpp" << 'EOF'
#include <meta>

struct SmallPt { int x; int y; };
struct BigPt { long long a; long long b; long long c; long long d; };

SmallPt make_small(int v) post(r : r.x == v && r.y == v + 1) {
	return SmallPt{v, v + 1};
}

BigPt make_big(long long v) post(r : r.a == v && r.d == v + 3) {
	return BigPt{v, v + 1, v + 2, v + 3};
}

int g_val = 99;
int& get_ref() post(r : r == 99) {
	return g_val;
}

consteval std::meta::info_range get_fields(std::meta::info t) {
	return std::meta::nonstatic_data_members_of(t);
}

namespace refl_ns {
	constexpr auto small_fields = std::meta::nonstatic_data_members_of(^^SmallPt);
}

struct OverloadBox {
	int pick(double) { return 1; }
	int pick(this OverloadBox&, int) { return 2; }
	static int spick(int) { return 10; }
	int spick(this OverloadBox&, double) { return 20; }
};

int refl_local_int() {
	int x = 1;
	static_assert(std::meta::type_of(^^x) == ^^int);
	return x;
}

int refl_local_double() {
	double x = 2.0;
	static_assert(std::meta::type_of(^^x) == ^^double);
	return (int)x;
}

int g_calls = 0;
SmallPt make_point_once() {
	g_calls += 1;
	return SmallPt{10, 20};
}

int main() {
	SmallPt sp = make_small(5);
	if (sp.x != 5 || sp.y != 6) return 1;
	BigPt bp = make_big(10);
	if (bp.a != 10 || bp.d != 13) return 2;
	if (get_ref() != 99) return 3;

	int sum1 = 0;
	template for (constexpr auto m : get_fields(^^SmallPt)) {
		sum1 += sp.[: m :];
	}
	if (sum1 != 11) return 4;

	int sum2 = 0;
	template for (constexpr auto m : refl_ns::small_fields) {
		sum2 += sp.[: m :];
	}
	if (sum2 != 11) return 5;

	OverloadBox ob;
	if (ob.pick(42) != 2) return 6;
	if (ob.pick(3.14) != 1) return 7;
	if (ob.spick(42) != 10) return 9;
	if (ob.spick(3.14) != 20) return 10;
	if (refl_local_int() + refl_local_double() != 3) return 11;

	int sum3 = 0;
	template for (auto f : make_point_once()) {
		sum3 += f;
	}
	if (sum3 != 30 || g_calls != 1) return 8;
	return 0;
}
EOF
"$ECP" -std=c++26 -fcontracts=enforce "$OUT_DIR/edge_ok.cpp" -o "$OUT_DIR/edge_ok"
"$OUT_DIR/edge_ok"
echo "PASS: Edge cases (struct post, consteval/ns info_range, deducing-this ranking, template-for single eval)"

# Contract violation diagnostic prints actual predicate text
cat > "$OUT_DIR/edge_predtxt.cpp" << 'EOF'
int check_pos(int x) pre(x > 0) { return x; }
int main() { return check_pos(-3); }
EOF
"$ECP" -std=c++26 -fcontracts=observe "$OUT_DIR/edge_predtxt.cpp" -o "$OUT_DIR/edge_predtxt"
"$OUT_DIR/edge_predtxt" 2> "$OUT_DIR/edge_predtxt.err" || true
grep -q "x > 0" "$OUT_DIR/edge_predtxt.err"
echo "PASS: Contract violation prints actual predicate expression text"

# Reject mutating int& return binding inside post
cat > "$OUT_DIR/edge_refpost_err.cpp" << 'EOF'
int g = 1;
int& bad() post(r : (r = 2, true)) { return g; }
int main() { return bad(); }
EOF
if "$ECP" -std=c++26 "$OUT_DIR/edge_refpost_err.cpp" -o "$OUT_DIR/edge_refpost_err" 2>/dev/null; then
	echo "FAIL: mutating int& return in post should fail"
	exit 1
fi
echo "PASS: Rejects mutating reference return binding inside post"

# Reject free function with explicit this parameter
cat > "$OUT_DIR/edge_freethis_err.cpp" << 'EOF'
void bad_free(this int x) {}
int main() { return 0; }
EOF
if "$ECP" -std=c++26 "$OUT_DIR/edge_freethis_err.cpp" -o "$OUT_DIR/edge_freethis_err" 2>/dev/null; then
	echo "FAIL: free function with explicit this should fail"
	exit 1
fi
echo "PASS: Rejects free function with explicit this parameter"

# Reject out-of-bounds pack index (type pack and value pack)
cat > "$OUT_DIR/edge_oob_type_err.cpp" << 'EOF'
template<typename... Ts>
using Bad = Ts...[5];
int main() { Bad<int, long> x = 0; return x; }
EOF
if "$ECP" -std=c++26 "$OUT_DIR/edge_oob_type_err.cpp" -o "$OUT_DIR/edge_oob_type_err" 2>/dev/null; then
	echo "FAIL: OOB type pack index should fail"
	exit 1
fi
cat > "$OUT_DIR/edge_oob_val_err.cpp" << 'EOF'
template<typename... Ts>
int bad_val(Ts... xs) { return xs...[3]; }
int main() { return bad_val(1, 2); }
EOF
if "$ECP" -std=c++26 "$OUT_DIR/edge_oob_val_err.cpp" -o "$OUT_DIR/edge_oob_val_err" 2>/dev/null; then
	echo "FAIL: OOB value pack index should fail"
	exit 1
fi
echo "PASS: Rejects out-of-bounds type and value pack indexing"

# User static_assert message via constexpr var and consteval function
cat > "$OUT_DIR/edge_sa_msg.cpp" << 'EOF'
struct Msg { const char* s; constexpr Msg(const char* p) : s(p) {} };
consteval Msg make_msg() { return Msg("from_consteval_msg"); }
constexpr Msg g_msg = Msg("from_constexpr_var");
static_assert(false, make_msg());
static_assert(false, g_msg);
int main() {
	constexpr Msg l_msg("from_local_var");
	static_assert(false, l_msg);
	return 0;
}
EOF
"$ECP" -std=c++26 "$OUT_DIR/edge_sa_msg.cpp" -o "$OUT_DIR/edge_sa_msg" 2> "$OUT_DIR/edge_sa_msg.err" && { echo "FAIL: static_assert(false) should fail"; exit 1; } || true
grep -q "from_consteval_msg" "$OUT_DIR/edge_sa_msg.err"
grep -q "from_constexpr_var" "$OUT_DIR/edge_sa_msg.err"
grep -q "from_local_var" "$OUT_DIR/edge_sa_msg.err"
echo "PASS: User static_assert messages from constexpr var and consteval fn"

# Reflection template .bmi v5 round-trip
cat > "$OUT_DIR/refl_mod.cppm" << 'EOF'
module;
#include <meta>
export module refl_mod;
export template<typename T>
typename [: ^^T :] refl_echo(typename [: ^^T :] v) {
	return v;
}
EOF
cat > "$OUT_DIR/refl_use.cpp" << 'EOF'
import refl_mod;
int main() {
	if (refl_echo<int>(77) != 77) return 1;
	return 0;
}
EOF
"$ECP" -std=c++26 -fmodules-cache-path="$OUT_DIR/bmi_r" "$OUT_DIR/refl_mod.cppm" "$OUT_DIR/refl_use.cpp" -o "$OUT_DIR/refl_use"
"$OUT_DIR/refl_use"
echo "PASS: Reflection template .bmi v5 round-trip"

echo "=== All ecp C++26 tests passed ==="
