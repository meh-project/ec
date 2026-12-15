#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cstdarg>
#include <cmath>
#include <climits>
#include <cassert>
#include <limits>
#include <vector>
#include <string>
#include <string_view>
#include <map>
#include <unordered_map>
#include <format>
#include <iostream>
#include <sstream>

import <array>;
import m5_gmf;

#if !defined(__ECP__) || __cplusplus < 202002L
#error "missing expected C++ predefined macros"
#endif

#if defined(__cpp_exceptions) || defined(__cpp_rtti)
#error "exceptions/RTTI macros must be off under default -fno-runtime"
#endif

#ifndef M5_TAG
#define M5_TAG 0
#endif

static int g_dtor_count = 0;

struct Guard {
	int id;
	Guard(int i) : id(i) {}
	~Guard() { g_dtor_count += id; }
};

struct PackedBits {
	unsigned int a : 3;
	unsigned int b : 5;
	int s : 4;
	unsigned int flag : 1;
};

static int test_goto_raii() {
	g_dtor_count = 0;
	int iter = 0;
retry:
	Guard g_outer(10);
	{
		Guard g_inner(1);
		iter += 1;
		if (iter < 3) {
			goto retry;
		}
		if (iter == 3) {
			goto done;
		}
	}
done:
	// At done:, g_outer is still in scope (2 full unwinds of 11 + 1 inner unwind of 1 = 23).
	// On return, g_outer unwinds once more (+10 -> g_dtor_count == 33).
	return g_dtor_count;
}

static int test_do_while() {
	int n = 0;
	int sum = 0;
	do {
		n += 1;
		sum += n;
	} while (n < 5);
	return sum; // 15
}

static int test_bitfields() {
	PackedBits pb;
	pb.a = 5;
	pb.b = 19;
	pb.s = -3;
	pb.flag = 1;
	pb.a += 2; // 7
	pb.b -= 4; // 15
	if (sizeof(PackedBits) > 8) { return -1; }
	if (pb.a != 7) { return -2; }
	if (pb.b != 15) { return -3; }
	if (pb.s != -3) { return -4; }
	if (pb.flag != 1) { return -5; }
	return 1;
}

int main() {
	using namespace m5;

	assert(M5_TAG == 77);
	assert(add_v1(20, 22) == 42);
	assert(sum_va(4, 10, 20, 30, 40) == 100);
	assert(test_goto_raii() == 23);
	assert(g_dtor_count == 33);
	assert(test_do_while() == 15);
	assert(test_bitfields() == 1);
	assert(std::numeric_limits<int>::max() == INT_MAX);

	std::array<int, 3> arr;
	arr[0] = 3; arr[1] = 4; arr[2] = 5;
	assert(arr.size() == 3 && arr[2] == 5);

	std::vector<int> v;
	v.push_back(10);
	v.push_back(20);
	assert(v.size() == 2 && v[0] + v[1] == 30);

	std::map<std::string, int> mp;
	mp.insert(std::string("alpha"), 7);
	assert(mp.contains(std::string("alpha")));

	std::unordered_map<std::string, int> ump;
	ump.insert(std::string("beta"), 9);
	assert(ump.contains(std::string("beta")));

	char sbuf[64];
	int sn = std::snprintf(sbuf, sizeof(sbuf), "va=%d", sum_va(3, 1, 2, 3));
	assert(sn == 4 && std::strcmp(sbuf, "va=6") == 0);

	std::ostringstream oss;
	oss << "ecp M5 ok=" << true << " tag=" << M5_TAG << " sum=" << sum_va(4, 10, 20, 30, 40);
	std::string line = oss.str();
	assert(line == "ecp M5 ok=true tag=77 sum=100");

	std::cout << line << std::endl;
	return 0;
}
