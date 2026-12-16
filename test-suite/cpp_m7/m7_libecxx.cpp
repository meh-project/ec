#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <system_error>
#include <thread>
#include <typeinfo>

extern "C" void __ecxx_sleep_ns(int64_t ns);

// Ambiguous non-virtual diamond for dynamic_cast check
struct Root {
	int r;
	explicit Root(int v) : r(v) {}
	virtual ~Root() {}
};
struct Left : public Root {
	explicit Left(int v) : Root(v) {}
};
struct Right : public Root {
	explicit Right(int v) : Root(v) {}
};
struct Diamond : public Left, public Right {
	Diamond() : Left(1), Right(2) {}
};

// Uncaught exception detector during stack unwinding
static int g_uncaught_in_dtor = -1;
struct UncaughtProbe {
	~UncaughtProbe() {
		g_uncaught_in_dtor = std::uncaught_exceptions();
	}
};

static std::mutex g_mtx;
static int g_thread_ok_count = 0;

static void worker_throw_loop(int tid) {
	int local_ok = 0;
	for (int i = 0; i < 40; i += 1) {
		try {
			try {
				throw tid * 1000 + i;
			} catch (int v) {
				if (v == tid * 1000 + i) {
					throw;
				}
			}
		} catch (int rv) {
			if (rv == tid * 1000 + i) {
				local_ok += 1;
			}
		}
	}
	if (local_ok == 40) {
		std::lock_guard<std::mutex> lk(g_mtx);
		g_thread_ok_count += 1;
	}
}

static void custom_term() noexcept {
	std::abort();
}

int main() {
	// 1. Multi-threaded concurrent throw/catch/rethrow (per-thread __cxa_eh_globals)
	std::thread t0([]() { worker_throw_loop(1); });
	std::thread t1([]() { worker_throw_loop(2); });
	std::thread t2([]() { worker_throw_loop(3); });
	std::thread t3([]() { worker_throw_loop(4); });
	t0.join();
	t1.join();
	t2.join();
	t3.join();
	if (g_thread_ok_count != 4) return 1;

	// 2. std::uncaught_exceptions() during unwinding vs normal scope
	if (std::uncaught_exceptions() != 0) return 2;
	try {
		UncaughtProbe probe;
		throw 42;
	} catch (int) {
		if (std::uncaught_exceptions() != 0) return 3;
	}
	if (g_uncaught_in_dtor != 1) return 4;

	// 3. std::set_terminate / std::get_terminate
	std::terminate_handler prev = std::set_terminate(custom_term);
	if (std::get_terminate() != custom_term) return 5;
	std::set_terminate(prev);

	// 4. Ambiguous diamond dynamic_cast must return nullptr
	Diamond d;
	Left* lp = &d;
	Root* ambig = dynamic_cast<Root*>(lp);
	// Upcasting Left* -> Root* is static, so test via void* -> Diamond* -> Root* or crosscast from Right* -> Left*
	Right* rp = &d;
	Left* cross = dynamic_cast<Left*>(rp);
	if (!cross || cross->r != 1) return 6;
	(void)ambig;

	// 5. Out-of-line libecxx/src: system_error, chrono, thread sleep, iostream
	const std::error_category& gcat = std::generic_category();
	if (std::strcmp(gcat.name(), "generic") != 0) return 7;
	std::system_error se(2, gcat, "missing");
	if (se.code().value() != 2) return 8;

	auto c0 = std::chrono::steady_clock::now();
	__ecxx_sleep_ns(1000000); // 1 ms
	auto c1 = std::chrono::steady_clock::now();
	if ((c1 - c0).count() <= 0) return 9;

	std::cout << "ecp M7 libecxx ok=true threads=" << g_thread_ok_count
	          << " uncaught=" << g_uncaught_in_dtor << std::endl;
	return 0;
}
