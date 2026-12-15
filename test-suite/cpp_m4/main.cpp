import std;

// 1. Abstract base, virtual dispatch, virtual destructor, override, final
int g_dtor_count = 0;

struct Shape {
	int id;
	Shape(int i) noexcept : id(i) {}
	virtual ~Shape() { g_dtor_count += 1; }
	virtual int area() const = 0;
};

struct Rect final : public Shape {
	int w;
	int h;
	Rect(int i, int width, int height) noexcept : Shape(i), w(width), h(height) {}
	~Rect() override { g_dtor_count += 10; }
	int area() const override final { return w * h; }
};

// 2. Multiple inheritance + secondary-base this-adjustment thunk
struct BaseA {
	int a;
	BaseA(int v) noexcept : a(v) {}
	virtual ~BaseA() {}
	virtual int valA() const { return a; }
};

struct BaseB {
	int b;
	BaseB(int v) noexcept : b(v) {}
	virtual ~BaseB() {}
	virtual int valB() const { return b; }
};

struct Combined : public BaseA, public BaseB {
	int extra;
	Combined(int x, int y, int z) noexcept : BaseA(x), BaseB(y), extra(z) {}
	~Combined() override { g_dtor_count += 100; }
	int valB() const override { return a + b + extra; }
};

// 2b. Defaulted virtual destructor must still be non-trivial & dispatch polymorphically
struct DefaultVirtBase {
	virtual ~DefaultVirtBase() = default;
	virtual int tag() const { return 1; }
};
struct DefaultVirtDerived : public DefaultVirtBase {
	~DefaultVirtDerived() override { g_dtor_count += 1000; }
	int tag() const override { return 2; }
};

// 3. Friend class, friend function, and inline friend function + [this] lambda capture
class Vault {
private:
	int secret_;
public:
	Vault(int s) noexcept : secret_(s) {}
	friend int open_vault(const Vault& v) noexcept;
	friend int peek_inline(const Vault& v) noexcept { return v.secret_ + 1; }
	friend class Auditor;
	int helper() const noexcept { return secret_ * 3; }
	int run_this_lambda(int add) const {
		auto fn = [this, add]() { return this->secret_ + helper() + add; };
		return fn();
	}
};

int open_vault(const Vault& v) noexcept { return v.secret_; }

class Auditor {
public:
	static int inspect(const Vault& v) noexcept { return v.secret_ * 2; }
};

int may_throw_fn() { return 1; }
int apply_fn_ptr(int (*fn)(int), int v) { return fn(v); }

static_assert(noexcept(open_vault(Vault(1))));
static_assert(!noexcept(may_throw_fn()));

int main() {
	// 1. Polymorphism + virtual delete
	Shape* sp = new Rect(7, 3, 4);
	int a1 = sp->area(); // 12
	delete sp;
	if (a1 != 12 || g_dtor_count != 11) { return 1; }

	// 2. Multiple inheritance + thunk + downcast + secondary-base virtual delete
	Combined comb(10, 20, 5);
	BaseB* bp = &comb;
	if (bp->valB() != 35) { return 2; }
	Combined* back = static_cast<Combined*>(bp);
	if (back->a != 10 || back->extra != 5) { return 3; }

	BaseB* heap_b = new Combined(1, 2, 3);
	if (heap_b->valB() != 6) { return 22; }
	delete heap_b; // must adjust `this`, run ~Combined(), and free complete object
	if (g_dtor_count != 111) { return 23; }

	DefaultVirtBase* dvb = new DefaultVirtDerived();
	if (dvb->tag() != 2) { return 24; }
	delete dvb;
	if (g_dtor_count != 1111) { return 25; }

	// 3. Friend access (out-of-line, inline, class) + [this] lambda capture
	Vault v(21);
	if (open_vault(v) != 21 || peek_inline(v) != 22 || Auditor::inspect(v) != 42) { return 4; }
	if (v.run_this_lambda(5) != 89) { return 26; }

	// 4. Lambdas (value capture, ref capture, non-trivial struct capture, mutable, captureless -> fn ptr)
	int factor = 3;
	int acc = 0;
	auto mul = [factor](int x) { return x * factor; };
	auto add_to = [&acc](int x) { acc += x; return acc; };
	std::string cap_str("hello_lambda");
	auto str_len_fn = [cap_str]() { return static_cast<int>(cap_str.size()); };
	if (str_len_fn() != 12 || cap_str != "hello_lambda") { return 27; }
	int base_n = 1;
	auto counter = [base_n](int step) mutable { base_n += step; return base_n; };
	if (counter(2) != 3 || counter(4) != 7 || base_n != 1) { return 21; }
	int (*dbl)(int) = [](int x) -> int { return x * 2; };
	if (mul(4) != 12) { return 5; }
	if (add_to(5) != 5 || add_to(7) != 12 || acc != 12) { return 6; }
	if (dbl(6) != 12 || apply_fn_ptr([](int x) { return x + 10; }, 5) != 15) { return 7; }

	// 5. std::function (type-erased lambda + copy/move)
	int bias = 100;
	std::function<int(int)> f1 = [bias](int x) { return x + bias; };
	std::function<int(int)> f2 = f1;
	if (!f1.valid() || f1(23) != 123 || f2(7) != 107) { return 8; }

	// 6. std::format & std::to_string
	std::string fmt_res = std::format("a={} b={} ok={} {{}}", 42, "ecp", true);
	if (fmt_res != "a=42 b=ecp ok=true {}") { return 9; }

	// 7. std::map (sorted keys)
	std::map<std::string, int> m;
	m.insert(std::string("cherry"), 3);
	m.insert(std::string("apple"), 1);
	m[std::string("banana")] = 2;
	if (m.size() != 3 || !m.contains(std::string("banana")) || m[std::string("apple")] != 1) { return 10; }
	std::string order;
	for (auto& kv : m) {
		order.append(kv.first);
		order.push_back(',');
	}
	if (order != "apple,banana,cherry,") { return 11; }
	m.erase(std::string("banana"));
	if (m.size() != 2 || m.contains(std::string("banana"))) { return 12; }
	std::map<std::string, int> m_copy = m;
	m_copy[std::string("date")] = 4;
	if (m.size() != 2 || m_copy.size() != 3 || m_copy[std::string("apple")] != 1) { return 28; }

	// 8. std::unordered_map (rehashing + erase + tombstones + copy)
	std::unordered_map<std::string, int> um;
	for (int i = 0; i < 24; ++i) {
		std::string k = std::format("k{}", i);
		um[k] = i * 10;
	}
	if (um.size() != 24 || um[std::string("k17")] != 170) { return 13; }
	um.erase(std::string("k17"));
	if (um.contains(std::string("k17")) || um.size() != 23) { return 14; }
	std::unordered_map<std::string, int> um_copy = um;
	if (um_copy.size() != 23 || um_copy[std::string("k5")] != 50) { return 29; }

	// 9. std::filesystem (including path copy/assign)
	std::filesystem::path dir("/tmp/ecp_m4_fs_test");
	std::filesystem::path dir_copy = dir;
	dir_copy = dir;
	if (dir_copy != dir) { return 30; }
	std::filesystem::create_directory(dir);
	std::filesystem::path file = dir / "hello.txt";
	if (file.filename() != std::filesystem::path("hello.txt")) { return 15; }
	if (file.extension() != std::filesystem::path(".txt")) { return 16; }
	if (!std::filesystem::write_file(file, std::string_view("hello m4"))) { return 17; }
	if (!std::filesystem::exists(file)) { return 18; }
	std::string content = std::filesystem::read_file(file);
	std::filesystem::remove(file);
	std::filesystem::remove(dir);
	if (content != "hello m4") { return 19; }

	// 10. std::mutex + std::lock_guard + std::thread
	std::mutex mtx;
	int shared = 0;
	std::thread t1([&mtx, &shared]() {
		for (int i = 0; i < 500; ++i) {
			std::lock_guard<std::mutex> g(mtx);
			shared += 1;
		}
	});
	std::thread t2([&mtx, &shared]() {
		for (int i = 0; i < 500; ++i) {
			std::lock_guard<std::mutex> g(mtx);
			shared += 1;
		}
	});
	t1.join();
	t2.join();
	if (shared != 1000) { return 20; }

	std::println(std::format("ecp M4 ok=true shared={} area={}", shared, a1));
	return 0;
}
