#include <boost/array.hpp>
#include <boost/algorithm/clamp.hpp>
#include <boost/algorithm/cxx11/all_of.hpp>
#include <boost/hash2/fnv1a.hpp>
#include <boost/assert.hpp>
#include <cstdio>
#include <stdexcept>

int main() {
	// 1. boost::array + exception handling on at()
	boost::array<int, 5> arr = {{ 2, 4, 6, 8, 10 }};
	BOOST_ASSERT(arr.size() == 5);
	BOOST_ASSERT(arr.front() == 2 && arr.back() == 10);

	bool caught = false;
	try {
		(void)arr.at(99);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	BOOST_ASSERT(caught);

	// 2. boost::algorithm::clamp + all_of with lambda
	int c1 = boost::algorithm::clamp(15, 0, 10);
	int c2 = boost::algorithm::clamp(-5, 0, 10);
	int c3 = boost::algorithm::clamp(7, 0, 10);
	BOOST_ASSERT(c1 == 10 && c2 == 0 && c3 == 7);

	bool all_even = boost::algorithm::all_of(arr.begin(), arr.end(), [](int x) { return (x % 2) == 0; });
	BOOST_ASSERT(all_even);

	// 3. boost::hash2::fnv1a_64
	boost::hash2::fnv1a_64 h;
	const char msg[] = "hello boost";
	h.update(msg, 11);
	unsigned long long digest = h.result();
	BOOST_ASSERT(digest != 0);

	std::printf("boost L3 ok clamp=%d even=%d fnv1a=%llx\n", c1 + c2 + c3, all_even ? 1 : 0, digest);
	return 0;
}
