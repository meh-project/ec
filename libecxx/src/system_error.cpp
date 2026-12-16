#include <system_error>
#include <cstring>
#include <cstdint>

extern "C" char* strerror(int errnum);

namespace std {

namespace {

class _EcxxGenericCategory : public error_category {
public:
	_EcxxGenericCategory() noexcept {}
	const char* name() const noexcept override { return "generic"; }
	string message(int ev) const override {
		const char* s = strerror(ev);
		return string(s ? s : "unknown error");
	}
};

class _EcxxSystemCategory : public error_category {
public:
	_EcxxSystemCategory() noexcept {}
	const char* name() const noexcept override { return "system"; }
	string message(int ev) const override {
		const char* s = strerror(ev);
		return string(s ? s : "unknown error");
	}
};

static uint64_t g_generic_buf[4];
static int g_generic_ready = 0;

static uint64_t g_system_buf[4];
static int g_system_ready = 0;

} // namespace

const error_category& generic_category() noexcept {
	if (!g_generic_ready) {
		new (g_generic_buf) _EcxxGenericCategory();
		g_generic_ready = 1;
	}
	return *reinterpret_cast<const error_category*>(g_generic_buf);
}

const error_category& system_category() noexcept {
	if (!g_system_ready) {
		new (g_system_buf) _EcxxSystemCategory();
		g_system_ready = 1;
	}
	return *reinterpret_cast<const error_category*>(g_system_buf);
}

} // namespace std
