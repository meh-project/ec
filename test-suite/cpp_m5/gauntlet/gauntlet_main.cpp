#define FMT_EXCEPTIONS 0
#define JSON_NOEXCEPTION 1
#define CATCH_CONFIG_NO_EXCEPTIONS 1

#include "mini_fmt.hpp"
#include "mini_json.hpp"
#include "mini_catch2.hpp"

static void test_fmt_suite() {
	SECTION("basic formatting") {
		REQUIRE(::fmt::min_of(10, 4) == 4);
		REQUIRE(::fmt::max_of(10, 4) == 10);
		std::string s = ::fmt::format("hello {} = {} ({{ok={}}})", "world", 42, true);
		REQUIRE(s == "hello world = 42 ({ok=true})");
	}
}

static void test_json_suite() {
	SECTION("parse and query") {
		nlohmann::json doc = nlohmann::json::parse("{\"name\":\"ecp\",\"ver\":5,\"ok\":true,\"nums\":[1,2,3]}");
		REQUIRE(doc.is_object());
		REQUIRE(doc.contains(std::string("name")));
		REQUIRE(doc.find_key(std::string("name"))->get_string() == "ecp");
		REQUIRE(doc.find_key(std::string("ver"))->get_int() == 5);
		REQUIRE(doc.find_key(std::string("ok"))->get_bool() == true);

		nlohmann::json* nums = doc.find_key(std::string("nums"));
		REQUIRE(nums != nullptr);
		REQUIRE(nums->is_array());
		REQUIRE(nums->size() == 3);
		REQUIRE(nums->at(0).get_int() == 1);
		REQUIRE(nums->at(2).get_int() == 3);
		REQUIRE(nums->dump() == "[1,2,3]");
	}
}

int main() {
	test_fmt_suite();
	test_json_suite();
	std::cout << "gauntlet passed=" << ::Catch::g_passed
	          << " failed=" << ::Catch::g_failed << std::endl;
	return ::Catch::g_failed == 0 ? 0 : 1;
}
