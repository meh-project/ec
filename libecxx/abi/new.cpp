#include <cstddef>
#include <cstdint>
#include <cstdlib>

extern "C" {
#ifndef _WIN32
int sched_yield();
#endif
}

extern "C" void __cxa_pure_virtual() {
	std::abort();
}

// Per-guard lock-free Itanium ABI guard protocol:
//   byte 0: 0 = uninitialised, 1 = initialised (acquire/release)
//   byte 1: 0 = idle, 1 = initialisation in progress (per-guard spin/yield lock)
// Using a per-guard lock byte avoids single-threaded deadlock when one static
// initialiser invokes a function that initialises a different local static.
extern "C" int __cxa_guard_acquire(int64_t* guard) {
	if (!guard) {
		return 0;
	}
	uint8_t* b = reinterpret_cast<uint8_t*>(guard);
	// __ATOMIC_ACQUIRE = 2, __ATOMIC_RELEASE = 3, __ATOMIC_ACQ_REL = 4
	if (__atomic_load_n(&b[0], 2) != 0) {
		return 0;
	}
	for (;;) {
		uint8_t expected = 0;
		if (__atomic_compare_exchange_n(&b[1], &expected, static_cast<uint8_t>(1), false, 4, 2)) {
			if (__atomic_load_n(&b[0], 2) != 0) {
				__atomic_store_n(&b[1], static_cast<uint8_t>(0), 3);
				return 0;
			}
			return 1;
		}
		if (__atomic_load_n(&b[0], 2) != 0) {
			return 0;
		}
#ifndef _WIN32
		sched_yield();
#endif
	}
}

extern "C" void __cxa_guard_release(int64_t* guard) {
	if (!guard) {
		return;
	}
	uint8_t* b = reinterpret_cast<uint8_t*>(guard);
	__atomic_store_n(&b[0], static_cast<uint8_t>(1), 3);
	__atomic_store_n(&b[1], static_cast<uint8_t>(0), 3);
}

extern "C" void __cxa_guard_abort(int64_t* guard) {
	if (!guard) {
		return;
	}
	uint8_t* b = reinterpret_cast<uint8_t*>(guard);
	__atomic_store_n(&b[1], static_cast<uint8_t>(0), 3);
}

// Itanium ABI global operator new / operator delete entry points
extern "C" void* _Znwm(size_t sz) {
	if (sz == 0) {
		sz = 1;
	}
	void* p = std::malloc(sz);
	if (!p) {
		std::abort();
	}
	return p;
}

extern "C" void* _Znam(size_t sz) {
	return _Znwm(sz);
}

extern "C" void _ZdlPv(void* p) {
	std::free(p);
}

extern "C" void _ZdaPv(void* p) {
	std::free(p);
}

extern "C" void _ZdlPvm(void* p, size_t) {
	std::free(p);
}

extern "C" void _ZdaPvm(void* p, size_t) {
	std::free(p);
}
