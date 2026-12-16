#include <cstddef>
#include <cstdint>
#include <cstdlib>

extern "C" {
#ifndef _WIN32
int pthread_mutex_init(void* mtx, const void* attr);
int pthread_mutex_lock(void* mtx);
int pthread_mutex_unlock(void* mtx);
#endif
}

extern "C" void __cxa_pure_virtual() {
	std::abort();
}

namespace {

#ifndef _WIN32
// 64 bytes covers pthread_mutex_t on macOS (64 B), Linux glibc/musl (40 B), and FreeBSD (8 B)
static uint64_t g_guard_mtx[8];
static int g_guard_mtx_ready = 0;

static void guard_lock() {
	if (!g_guard_mtx_ready) {
		pthread_mutex_init(g_guard_mtx, nullptr);
		g_guard_mtx_ready = 1;
	}
	pthread_mutex_lock(g_guard_mtx);
}

static void guard_unlock() {
	pthread_mutex_unlock(g_guard_mtx);
}
#else
static void guard_lock() {}
static void guard_unlock() {}
#endif

} // namespace

extern "C" int __cxa_guard_acquire(int64_t* guard) {
	if (!guard) {
		return 0;
	}
	uint8_t* flag = reinterpret_cast<uint8_t*>(guard);
	if (*flag != 0) {
		return 0;
	}
	guard_lock();
	if (*flag != 0) {
		guard_unlock();
		return 0;
	}
	return 1;
}

extern "C" void __cxa_guard_release(int64_t* guard) {
	if (guard) {
		uint8_t* flag = reinterpret_cast<uint8_t*>(guard);
		*flag = 1;
	}
	guard_unlock();
}

extern "C" void __cxa_guard_abort(int64_t* guard) {
	(void)guard;
	guard_unlock();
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
