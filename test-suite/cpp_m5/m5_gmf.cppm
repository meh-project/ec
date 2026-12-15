module;
#include <cstdint>
#include <cstdarg>

export module m5_gmf;

export namespace m5 {
	typedef int32_t i32;

	inline namespace v1 {
		int add_v1(i32 a, i32 b) {
			return a + b;
		}
	}

	int sum_va(int count, ...) {
		va_list ap;
		va_start(ap, count);
		int total = 0;
		for (int i = 0; i < count; ++i) {
			total += va_arg(ap, int);
		}
		va_end(ap);
		return total;
	}
}
