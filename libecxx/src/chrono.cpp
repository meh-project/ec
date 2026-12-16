#include <cstdint>

extern "C" {
	struct _ecxx_timespec_impl {
		int64_t tv_sec;
		int64_t tv_nsec;
	};
	int clock_gettime(int clk_id, _ecxx_timespec_impl* tp);
}

extern "C" int64_t __ecxx_steady_now_ns() {
	_ecxx_timespec_impl ts;
	ts.tv_sec = 0;
	ts.tv_nsec = 0;
#ifdef __APPLE__
	clock_gettime(6, &ts); // CLOCK_MONOTONIC
#else
	clock_gettime(1, &ts); // CLOCK_MONOTONIC
#endif
	return ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

extern "C" int64_t __ecxx_system_now_ns() {
	_ecxx_timespec_impl ts;
	ts.tv_sec = 0;
	ts.tv_nsec = 0;
	clock_gettime(0, &ts); // CLOCK_REALTIME
	return ts.tv_sec * 1000000000LL + ts.tv_nsec;
}
