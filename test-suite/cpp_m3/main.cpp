import std;

int g_live = 0;

struct Tracked {
	int id;
	Tracked(int v) : id(v) {
		g_live += 1;
	}
	Tracked(const Tracked& other) : id(other.id) {
		g_live += 1;
	}
	Tracked(Tracked&& other) : id(other.id) {
		other.id = -1;
		g_live += 1;
	}
	~Tracked() {
		g_live -= 1;
	}
};

// Compile-time type_traits & concepts checks
static_assert(std::is_same_v<int, int>);
static_assert(!std::is_same_v<int, long>);
static_assert(std::is_integral_v<int>);
static_assert(!std::is_integral_v<double>);
static_assert(std::is_pointer_v<int*>);
static_assert(std::is_trivially_destructible_v<int>);
static_assert(!std::is_trivially_destructible_v<Tracked>);
static_assert(std::is_same_v<std::remove_reference_t<int&>, int>);
static_assert(std::is_same_v<std::remove_const_t<const int>, int>);
static_assert(std::is_same_v<std::conditional_t<true, int, double>, int>);
static_assert(std::is_same_v<std::conditional_t<false, int, double>, double>);

// Compile-time constexpr function evaluation
constexpr int factorial(int n) {
	int res = 1;
	for (int i = 2; i <= n; ++i) {
		res = res * i;
	}
	return res;
}
static_assert(factorial(5) == 120);

// Constrained function template with requires-clause & if constexpr
template<typename T> requires std::integral<T>
constexpr T scale_integral(T x) {
	if constexpr (sizeof(T) >= 8) {
		return x * 3;
	} else {
		return x * 2;
	}
}
static_assert(scale_integral<int>(7) == 14);
static_assert(scale_integral<long>(7) == 21);

// Unrestricted union & alignas
union Number {
	int i;
	double d;
};
static_assert(sizeof(Number) == 8);

struct alignas(16) Aligned16 {
	char c;
};
static_assert(alignof(Aligned16) == 16);

std::expected<int, int> safe_div(int a, int b) {
	if (b == 0) {
		return std::unexpected<int>(-1);
	}
	return a / b;
}

int main() {
	// 1. Utility: pair, swap, exchange, tuple
	auto p = std::make_pair<int, int>(10, 20);
	std::swap(p.first, p.second);
	if (p.first != 20 || p.second != 10) { return 1; }
	int old_v = std::exchange(p.first, 99);
	if (old_v != 20 || p.first != 99) { return 2; }

	std::tuple<int, long, int> tup(3, 40, 5);
	if (std::get<0>(tup) != 3 || std::get<1>(tup) != 40 || std::get<2>(tup) != 5) {
		return 3;
	}

	// 2. Array, Span, Algorithm
	std::array<int, 5> arr;
	arr[0] = 5; arr[1] = 1; arr[2] = 4; arr[3] = 2; arr[4] = 3;
	std::sort(arr.begin(), arr.end());
	if (arr[0] != 1 || arr[4] != 5) { return 4; }
	std::reverse(arr.begin(), arr.end());
	if (arr[0] != 5 || arr[4] != 1) { return 5; }
	std::span<int> sp(arr.data(), arr.size());
	auto sub = sp.subspan(1, 3);
	if (sub.size() != 3 || sub[0] != 4 || sub[2] != 2) { return 6; }
	if (std::min(10, 3) != 3 || std::max(10, 3) != 10 || std::clamp(15, 0, 10) != 10) { return 7; }
	if (std::count(arr.begin(), arr.end(), 3) != 1) { return 8; }

	// 3. Vector<int> + Vector<Tracked> RAII
	{
		std::vector<int> vi;
		for (int i = 0; i < 12; ++i) {
			vi.push_back(i * 2);
		}
		if (vi.size() != 12 || vi[11] != 22) { return 9; }

		std::vector<Tracked> vt;
		vt.emplace_back(101);
		vt.emplace_back(202);
		vt.emplace_back(303);
		if (vt.size() != 3 || vt[1].id != 202) { return 10; }
		vt.pop_back();
		if (vt.size() != 2 || g_live != 2) { return 11; }
	}
	if (g_live != 0) { return 12; }

	// 4. unique_ptr + make_unique RAII
	{
		auto up = std::make_unique<Tracked>(77);
		if (!up.has_value() || up->id != 77 || g_live != 1) { return 13; }
		auto up2 = std::move(up);
		if (up.has_value() || !up2.has_value() || up2->id != 77) { return 14; }
	}
	if (g_live != 0) { return 15; }

	// 5. optional<Tracked> with alignas + placement new + explicit ~T()
	{
		std::optional<Tracked> opt;
		if (opt.has_value()) { return 16; }
		opt.emplace(55);
		if (!opt.has_value() || opt->id != 55 || g_live != 1) { return 17; }
		opt.reset();
		if (opt.has_value() || g_live != 0) { return 18; }
		opt.emplace(88);
		if (opt->id != 88 || g_live != 1) { return 19; }
	}
	if (g_live != 0) { return 20; }

	// 6. expected<int, int>
	auto ok_res = safe_div(84, 2);
	auto err_res = safe_div(84, 0);
	if (!ok_res.has_value() || ok_res.value() != 42) { return 21; }
	if (err_res.has_value() || err_res.error() != -1 || err_res.value_or(9) != 9) { return 22; }

	// 7. decltype + variadic println
	decltype(ok_res.value()) ans = ok_res.value();
	std::println("ecp M3 ok=", true, " ans=", ans);
	return 0;
}
