import std;

struct Tracker {
	int id;
	static int live_count;

	Tracker(int v) : id(v) { live_count += 1; }
	Tracker(const Tracker& o) : id(o.id) { live_count += 1; }
	Tracker(Tracker&& o) noexcept : id(o.id) { o.id = 0; live_count += 1; }
	~Tracker() { live_count -= 1; }

	static int live() { return live_count; }
};

int Tracker::live_count = 0;

struct Adder {
	int bias;
	Adder(int b) : bias(b) {}
	~Adder() = default;
	int operator()(int x) const { return x + bias; }
};

auto make_greeting(const std::string& who) {
	std::string res("Hello, ");
	res += who;
	res += "!";
	return res;
}

int main() {
	// 1. std::string_view (16-byte register-pair return) + ADL == + range-for
	std::string_view sv("ecp-m2-stdlib");
	auto sub = sv.substr(4, 2);
	if (sub != std::string_view("m2")) {
		return 1;
	}
	int sv_sum = 0;
	for (auto ch : sub) {
		sv_sum += static_cast<int>(ch);
	}
	// 'm' (109) + '2' (50) = 159
	if (sv_sum != 159) {
		return 2;
	}

	// 2. std::string (24-byte sret return) + copy/move + std::move + ADL +/==
	std::string name("world");
	std::string copy_name = name;
	std::string moved_name = std::move(copy_name);
	if (!copy_name.empty()) {
		return 3;
	}
	if (moved_name != "world") {
		return 4;
	}
	auto greet = make_greeting(moved_name);
	if (greet != "Hello, world!") {
		return 5;
	}
	auto combined = name + "!" ;
	if (combined != "world!") {
		return 6;
	}
	// Range-for over std::string
	int excl_count = 0;
	for (auto c : greet) {
		if (c == 33) {
			excl_count += 1;
		}
	}
	if (excl_count != 1) {
		return 7;
	}

	// 3. new / delete + static class members + placement new
	{
		Tracker* tp = new Tracker(42);
		if (Tracker::live() != 1 || tp->id != 42) {
			return 8;
		}
		delete tp;
		if (Tracker::live() != 0) {
			return 9;
		}
	}
	char raw[16];
	Tracker* placed = new (raw) Tracker(99);
	if (placed->id != 99 || Tracker::live() != 1) {
		return 10;
	}

	// 4. new[] / delete[] + range-for over C array
	int* arr = new int[4];
	arr[0] = 10;
	arr[1] = 20;
	arr[2] = 30;
	arr[3] = 40;
	int heap_sum = arr[0] + arr[1] + arr[2] + arr[3];
	delete[] arr;
	if (heap_sum != 100) {
		return 11;
	}

	int fixed[3];
	fixed[0] = 3;
	fixed[1] = 4;
	fixed[2] = 5;
	int fixed_sum = 0;
	for (auto x : fixed) {
		fixed_sum += x;
	}
	if (fixed_sum != 12) {
		return 12;
	}

	// 5. Functor operator() + = default dtor
	Adder add5(5);
	if (add5(37) != 42) {
		return 13;
	}

	std::println(greet);
	std::println(sub);
	std::println(42);
	std::println(true);
	return 0;
}
