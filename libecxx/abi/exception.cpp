#include <cstdlib>
#include <exception>

extern "C" unsigned int __ecxx_uncaught_exceptions();

namespace {

static void default_terminate() noexcept {
	std::abort();
}

static std::terminate_handler g_terminate_handler = default_terminate;

} // namespace

namespace std {

terminate_handler set_terminate(terminate_handler h) noexcept {
	terminate_handler prev = g_terminate_handler;
	g_terminate_handler = h ? h : default_terminate;
	return prev;
}

terminate_handler get_terminate() noexcept {
	return g_terminate_handler;
}

[[noreturn]] void terminate() noexcept {
	terminate_handler h = g_terminate_handler;
	if (h) {
		h();
	}
	std::abort();
}

int uncaught_exceptions() noexcept {
	return static_cast<int>(__ecxx_uncaught_exceptions());
}

bool uncaught_exception() noexcept {
	return __ecxx_uncaught_exceptions() != 0U;
}

} // namespace std
