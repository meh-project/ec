#include <boost/crc.hpp>
#include <boost/endian/conversion.hpp>
#include <boost/variant2/variant.hpp>
#include <boost/assert.hpp>
#include <cstdint>
#include <cstdio>

struct Visitor {
	int operator()(int x) const { return x * 2; }
	int operator()(double d) const { return static_cast<int>(d * 10.0); }
	int operator()(const char* s) const {
		int n = 0;
		while (s[n] != '\0') ++n;
		return n;
	}
};

int main() {
	// 1. boost::crc_32_type on standard check string "123456789" -> 0xCBF43926
	boost::crc_32_type crc;
	const char check[] = "123456789";
	crc.process_bytes(check, 9);
	std::uint32_t sum = crc.checksum();
	BOOST_ASSERT(sum == 0xCBF43926u);

	// 2. boost::endian::conversion
	std::uint32_t orig = 0x12345678u;
	std::uint32_t rev = boost::endian::endian_reverse(orig);
	BOOST_ASSERT(rev == 0x78563412u);
	std::uint32_t roundtrip = boost::endian::big_to_native(boost::endian::native_to_big(orig));
	BOOST_ASSERT(roundtrip == orig);

	// 3. boost::variant2::variant + visit + get + holds_alternative
	boost::variant2::variant<int, double, const char*> v(21);
	BOOST_ASSERT(boost::variant2::holds_alternative<int>(v));
	int r1 = boost::variant2::visit(Visitor{}, v);
	v = 3.5;
	BOOST_ASSERT(boost::variant2::holds_alternative<double>(v));
	int r2 = boost::variant2::visit(Visitor{}, v);
	v = "boost";
	BOOST_ASSERT(boost::variant2::holds_alternative<const char*>(v));
	int r3 = boost::variant2::visit(Visitor{}, v);

	int total = r1 + r2 + r3;
	BOOST_ASSERT(total == 82);

	std::printf("boost L4 ok crc=%08x rev=%08x var=%d\n", sum, rev, total);
	return 0;
}
