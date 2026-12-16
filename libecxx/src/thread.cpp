#include <cstdint>

extern "C" {
	struct _ecxx_sleep_ts {
		int64_t tv_sec;
		int64_t tv_nsec;
	};
	int nanosleep(const _ecxx_sleep_ts* req, _ecxx_sleep_ts* rem);
	int sched_yield();
}

extern "C" void __ecxx_sleep_ns(int64_t ns) {
	if (ns <= 0) {
		return;
	}
	_ecxx_sleep_ts req;
	req.tv_sec = ns / 1000000000LL;
	req.tv_nsec = ns % 1000000000LL;
	nanosleep(&req, nullptr);
}

extern "C" void __ecxx_yield() {
	sched_yield();
}
