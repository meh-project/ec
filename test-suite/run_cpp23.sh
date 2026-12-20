#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ECP="$ROOT/ecp"
OUT_DIR="$(mktemp -d /tmp/ecp_cpp23_XXXXXX)"
trap 'rm -rf "$OUT_DIR"' EXIT

echo "=== ecp C++23 test suite ==="

# --- 1A: Standards, Feature Macros, consteval & constinit ---
cat > "$OUT_DIR/std_macros.cpp" << 'EOF'
int main() {
#if defined(EXPECT_98)
	static_assert(__cplusplus == 199711L, "c++98");
#elif defined(EXPECT_11)
	static_assert(__cplusplus == 201103L, "c++11");
#elif defined(EXPECT_14)
	static_assert(__cplusplus == 201402L, "c++14");
#elif defined(EXPECT_17)
	static_assert(__cplusplus == 201703L, "c++17");
#elif defined(EXPECT_20)
	static_assert(__cplusplus == 202002L, "c++20");
	static_assert(__cpp_consteval == 201811L, "cpp20 consteval");
	static_assert(__cpp_constinit == 201907L, "cpp20 constinit");
#elif defined(EXPECT_23)
	static_assert(__cplusplus == 202302L, "c++23");
	static_assert(__cpp_consteval == 202211L, "cpp23 consteval");
	static_assert(__cpp_constinit == 201907L, "cpp23 constinit");
	static_assert(__cpp_constexpr >= 202211L, "cpp23 constexpr");
#elif defined(EXPECT_26)
	static_assert(__cplusplus == 202602L, "c++26");
	static_assert(__cpp_consteval == 202211L, "cpp26 consteval");
	static_assert(__cpp_constexpr >= 202406L, "cpp26 constexpr");
#endif
	return 0;
}
EOF

"$ECP" -std=c++98 -DEXPECT_98 "$OUT_DIR/std_macros.cpp" -o "$OUT_DIR/m98" && "$OUT_DIR/m98"
"$ECP" -std=c++03 -DEXPECT_98 "$OUT_DIR/std_macros.cpp" -o "$OUT_DIR/m03" && "$OUT_DIR/m03"
"$ECP" -std=c++11 -DEXPECT_11 "$OUT_DIR/std_macros.cpp" -o "$OUT_DIR/m11" && "$OUT_DIR/m11"
"$ECP" -std=c++14 -DEXPECT_14 "$OUT_DIR/std_macros.cpp" -o "$OUT_DIR/m14" && "$OUT_DIR/m14"
"$ECP" -std=c++17 -DEXPECT_17 "$OUT_DIR/std_macros.cpp" -o "$OUT_DIR/m17" && "$OUT_DIR/m17"
"$ECP" -std=c++20 -DEXPECT_20 "$OUT_DIR/std_macros.cpp" -o "$OUT_DIR/m20" && "$OUT_DIR/m20"
"$ECP" -std=c++23 -DEXPECT_23 "$OUT_DIR/std_macros.cpp" -o "$OUT_DIR/m23" && "$OUT_DIR/m23"
"$ECP" -std=c++26 -DEXPECT_26 "$OUT_DIR/std_macros.cpp" -o "$OUT_DIR/m26" && "$OUT_DIR/m26"
echo "PASS: 1A __cplusplus and feature-test macros (c++98..c++26)"

cat > "$OUT_DIR/consteval_constinit.cpp" << 'EOF'
consteval int sq(int x) { return x * x; }
consteval int sum_sq(int a, int b) { return sq(a) + sq(b); }

constinit int g_counter = sq(6);

int bump() {
	static constinit int local_c = 10;
	local_c += 5;
	return local_c;
}

int main() {
	constexpr int v = sum_sq(3, 4);
	static_assert(v == 25, "consteval nested");
	g_counter += v; // constinit is mutable (not const)
	int r1 = bump();
	int r2 = bump();
	int k = sq(7);
	if (g_counter != 61) return 1;
	if (r1 != 15 || r2 != 20) return 2;
	if (k != 49) return 3;
	return 0;
}
EOF
"$ECP" -std=c++23 "$OUT_DIR/consteval_constinit.cpp" -o "$OUT_DIR/ce_ci" && "$OUT_DIR/ce_ci"
echo "PASS: 1A consteval immediate functions and mutable constinit globals/statics"

# Negative test: consteval with runtime argument must fail
cat > "$OUT_DIR/bad_consteval.cpp" << 'EOF'
consteval int sq(int x) { return x * x; }
int main(int argc, char**) { return sq(argc); }
EOF
if "$ECP" -std=c++23 "$OUT_DIR/bad_consteval.cpp" -o "$OUT_DIR/bad_ce" 2>/dev/null; then
	echo "FAIL: consteval with runtime arg should fail to compile" >&2
	exit 1
fi
echo "PASS: 1A rejects consteval call with non-constant argument"

# Negative test: constinit with non-constant initialiser must fail
cat > "$OUT_DIR/bad_constinit.cpp" << 'EOF'
int runtime_val() { return 7; }
constinit int g = runtime_val();
int main() { return g; }
EOF
if "$ECP" -std=c++23 "$OUT_DIR/bad_constinit.cpp" -o "$OUT_DIR/bad_ci" 2>/dev/null; then
	echo "FAIL: constinit with runtime init should fail to compile" >&2
	exit 1
fi
echo "PASS: 1A rejects constinit with non-constant initialiser"

# Negative test: non-static local constinit must fail
cat > "$OUT_DIR/bad_local_constinit.cpp" << 'EOF'
int main() { constinit int x = 5; return x; }
EOF
if "$ECP" -std=c++23 "$OUT_DIR/bad_local_constinit.cpp" -o "$OUT_DIR/bad_lci" 2>/dev/null; then
	echo "FAIL: non-static local constinit should fail to compile" >&2
	exit 1
fi
echo "PASS: 1A rejects non-static local constinit"

# --- 1B: Multidimensional operator[], static operator()/operator[], Deducing this ---
cat > "$OUT_DIR/cpp23_ops.cpp" << 'EOF'
struct Matrix {
	int data[6];
	int& operator[](int r, int c) { return data[r * 3 + c]; }
	int operator[](int r, int c) const { return data[r * 3 + c]; }
	int operator[]() const { return data[0] + data[5]; }
};

struct StaticOps {
	static int operator()(int a, int b) { return a * 10 + b; }
	static int operator[](int a, int b) { return a + b * 100; }
};

struct BaseCounter {
	int base_val;
	template<typename Self>
	int doubled(this Self&& self) {
		return self.value() * 2;
	}
	int get_base(this const BaseCounter& self) { return self.base_val; }
};

struct DerivedCounter : BaseCounter {
	int extra;
	int value() const { return base_val + extra; }
};

struct Box {
	int v;
	auto& ref(this auto&& self) { return self.v; }
};

int main() {
	static_assert(__cpp_multidimensional_subscript >= 202110L, "multi subscript macro");
	static_assert(__cpp_static_call_operator >= 202207L, "static call macro");

	Matrix m{{1, 2, 3, 4, 5, 6}};
	m[1, 2] = 99;
	const Matrix& cm = m;
	if (cm[1, 2] != 99) return 1;
	if (cm[] != 100) return 2;

	StaticOps s;
	if (s(3, 4) != 34) return 3;
	if (s[2, 5] != 502) return 4;

	DerivedCounter dc;
	dc.base_val = 10;
	dc.extra = 11;
	if (dc.doubled() != 42) return 5;
	if (dc.get_base() != 10) return 6;

	Box b{7};
	b.ref() = 13;
	const Box& cb = b;
	if (cb.ref() != 13) return 7;

	auto fact = [](this auto&& self, int n) -> int {
		if (n <= 1) return 1;
		return n * self(n - 1);
	};
	if (fact(5) != 120) return 8;

	return 0;
}
EOF
"$ECP" -std=c++23 "$OUT_DIR/cpp23_ops.cpp" -o "$OUT_DIR/cpp23_ops" && "$OUT_DIR/cpp23_ops"
echo "PASS: 1B multidimensional operator[], static operator()/operator[], deducing this & recursive lambda"

# Negative test: explicit object parameter cannot be combined with const/static/virtual
cat > "$OUT_DIR/bad_this.cpp" << 'EOF'
struct Bad { int f(this Bad& self) const { return 0; } };
int main() { return 0; }
EOF
if "$ECP" -std=c++23 "$OUT_DIR/bad_this.cpp" -o "$OUT_DIR/bad_this" 2>/dev/null; then
	echo "FAIL: explicit this + const should fail to compile" >&2
	exit 1
fi
echo "PASS: 1B rejects explicit object parameter combined with const"

# --- 1C: if consteval, auto(x), uz/z suffixes, lambdas, static constexpr in constexpr, [[assume]] ---
cat > "$OUT_DIR/cpp23_exprs.cpp" << 'EOF'
consteval int only_compile_time(int x) { return x * 100; }

constexpr int dual_mode(int x) {
	if consteval {
		return only_compile_time(x);
	} else {
		return x + 1;
	}
}

constexpr int neg_dual(int x) {
	if ! consteval {
		return x + 2;
	} else {
		return only_compile_time(x);
	}
}

constexpr int table_lookup(int i) {
	static constexpr int tbl[4] = {10, 20, 30, 40};
	return tbl[i];
}

int main() {
	static_assert(__cpp_if_consteval >= 202106L, "if consteval macro");
	static_assert(__cpp_auto_cast >= 202110L, "auto cast macro");
	static_assert(__cpp_size_t_suffix >= 202011L, "size_t suffix macro");

	// if consteval vs runtime
	constexpr int ct1 = dual_mode(3);
	static_assert(ct1 == 300, "if consteval compile time");
	int rt_arg = 3;
	int rt1 = dual_mode(rt_arg);
	if (rt1 != 4) return 1;

	constexpr int ct2 = neg_dual(4);
	static_assert(ct2 == 400, "if ! consteval compile time");
	int rt2 = neg_dual(rt_arg);
	if (rt2 != 5) return 2;

	// auto(x) and auto{x} decay-copy
	const int cx = 42;
	auto c1 = auto(cx);
	c1 += 1;
	if (c1 != 43 || cx != 42) return 3;
	auto c2 = auto{cx};
	if (c2 != 42) return 4;

	// uz / zu / z suffixes
	auto u1 = 10uz;
	auto u2 = 20zu;
	auto s1 = 5z;
	static_assert(sizeof(u1) == sizeof(unsigned long), "uz size");
	static_assert(sizeof(u2) == sizeof(unsigned long), "zu size");
	static_assert(sizeof(s1) == sizeof(long), "z size");
	if (u1 + u2 != 30uz || s1 != 5z) return 5;

	// Parameterless lambda without () with mutable / -> Ret
	int acc = 10;
	auto bump = [acc] mutable -> int { acc += 5; return acc; };
	if (bump() != 15 || bump() != 20) return 6;

	// static constexpr local inside constexpr function
	static_assert(table_lookup(2) == 30, "static constexpr in constexpr");

	// [[assume(expr)]] without evaluating side effects
	int side = 0;
	[[assume(++side > 0)]];
	if (side != 0) return 7;

	return 0;
}
EOF
"$ECP" -std=c++23 "$OUT_DIR/cpp23_exprs.cpp" -o "$OUT_DIR/cpp23_exprs" && "$OUT_DIR/cpp23_exprs"
echo "PASS: 1C if consteval, auto(x), uz/z suffixes, parameterless lambdas, static constexpr, [[assume]]"

# --- 1D: C++23 Standard Library (<utility>, <optional>, <expected>, <bit>, <mdspan>, <print>) ---
cat > "$OUT_DIR/cpp23_stdlib.cpp" << 'EOF'
#include <utility>
#include <optional>
#include <expected>
#include <bit>
#include <mdspan>
#include <print>

enum class Color : unsigned char { Red = 1, Green = 2, Blue = 7 };

int classify(int x) {
	switch (x) {
	case 0: return 10;
	case 1: return 20;
	default: std::unreachable();
	}
}

int main() {
	// utility: to_underlying, forward_like, unreachable
	auto raw_c = std::to_underlying(Color::Blue);
	static_assert(sizeof(raw_c) == 1, "to_underlying preserves uint8_t");
	if (raw_c != 7) return 1;
	if (classify(1) != 20) return 2;

	int lv = 5;
	auto&& fl = std::forward_like<const int&>(lv);
	if (fl != 5) return 3;

	// optional monadic ops
	std::optional<int> o1(10);
	auto o2 = o1.transform([](int x) { return x * 3; })
	            .and_then([](int x) { return std::optional<int>(x + 12); });
	if (!o2.has_value() || *o2 != 42) return 4;

	std::optional<int> empty_o;
	auto o3 = empty_o.or_else([]() { return std::optional<int>(99); });
	if (!o3.has_value() || *o3 != 99) return 5;

	// expected monadic ops
	std::expected<int, int> e1(20);
	auto e2 = e1.transform([](int x) { return x + 1; })
	            .and_then([](int x) { return std::expected<int, int>(x * 2); });
	if (!e2.has_value() || *e2 != 42) return 6;

	std::expected<int, int> err1(std::unexpected<int>(5));
	auto err2 = err1.transform_error([](int e) { return e * 10; });
	if (err2.has_value() || err2.error() != 50) return 7;

	// <bit>
	static_assert(std::byteswap(static_cast<uint16_t>(0x1234)) == 0x3412, "byteswap16");
	static_assert(std::byteswap(static_cast<uint32_t>(0x12345678u)) == 0x78563412u, "byteswap32");
	static_assert(std::popcount(0b101101u) == 4, "popcount");
	static_assert(std::countl_zero(static_cast<uint8_t>(0x0Fu)) == 4, "countl_zero");
	static_assert(std::countr_zero(static_cast<uint8_t>(0x10u)) == 4, "countr_zero");
	static_assert(std::has_single_bit(64u) && !std::has_single_bit(65u), "has_single_bit");
	static_assert(std::bit_width(static_cast<uint8_t>(0x0Fu)) == 4, "bit_width");
	static_assert(std::rotl(static_cast<uint8_t>(0x81u), 1) == 0x03u, "rotl");
	static_assert(std::rotr(static_cast<uint8_t>(0x81u), 1) == 0xC0u, "rotr");
	float fv = 1.0f;
	uint32_t fbits = std::bit_cast<uint32_t>(fv);
	if (fbits != 0x3F800000u) return 8;

	// <mdspan>
	int buf[6] = {1, 2, 3, 4, 5, 6};
	std::mdspan<int, std::dextents<size_t, 2>> ms(buf, 2, 3);
	ms[1, 1] = 55;
	if (ms.size() != 6 || ms[1, 1] != 55 || buf[4] != 55) return 9;

	// <print>
	std::println("cpp23_stdlib ok {}", 42);
	return 0;
}
EOF
"$ECP" -std=c++23 "$OUT_DIR/cpp23_stdlib.cpp" -o "$OUT_DIR/cpp23_stdlib"
OUT_1D="$("$OUT_DIR/cpp23_stdlib")"
[[ "$OUT_1D" == "cpp23_stdlib ok 42" ]]
echo "PASS: 1D C++23 stdlib (<utility>, <optional>, <expected>, <bit>, <mdspan>, <print>)"

echo "=== All ecp C++23 tests passed ==="
