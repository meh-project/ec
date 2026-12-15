#ifndef MINI_CATCH2_HPP
#define MINI_CATCH2_HPP

#include <iostream>
#include <cstdlib>

#ifndef CATCH_CONFIG_NO_EXCEPTIONS
#define CATCH_CONFIG_NO_EXCEPTIONS 1
#endif

namespace Catch {
	static int g_passed = 0;
	static int g_failed = 0;

	inline void check_expr(bool ok, const char* expr, const char* file, int line, bool fatal) {
		if (ok) {
			g_passed += 1;
		} else {
			g_failed += 1;
			std::cerr << "FAIL " << file << ":" << line << ": " << expr << std::endl;
			if (fatal) {
				std::exit(1);
			}
		}
	}
}

#define REQUIRE(expr) do { ::Catch::check_expr((expr), #expr, __FILE__, __LINE__, true); } while (0)
#define CHECK(expr)   do { ::Catch::check_expr((expr), #expr, __FILE__, __LINE__, false); } while (0)
#define SECTION(name) if (true)

#endif
