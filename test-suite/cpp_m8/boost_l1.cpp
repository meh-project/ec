#include <boost/version.hpp>
#include <boost/config.hpp>
#include <boost/static_assert.hpp>
#include <boost/assert.hpp>
#include <boost/core/noncopyable.hpp>
#include <boost/core/ignore_unused.hpp>
#include <boost/core/swap.hpp>
#include <boost/cstdint.hpp>
#include <cstdio>

struct OnlyMovable : private boost::noncopyable {
	int value;
	explicit OnlyMovable(int v) : value(v) {}
};

int main() {
	BOOST_STATIC_ASSERT(BOOST_VERSION >= 108000);
	boost::int64_t a = 10;
	boost::int64_t b = 32;
	boost::swap(a, b);
	BOOST_ASSERT(a == 32 && b == 10);

	OnlyMovable m(42);
	int unused_var = 7;
	boost::ignore_unused(unused_var);

	std::printf("boost L1 ok version=%s sum=%lld\n", BOOST_LIB_VERSION, static_cast<long long>(a + b + m.value));
	return 0;
}
