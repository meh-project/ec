// M6 Catch2 v3-style + throwing fmt / nlohmann::json gauntlet
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <memory>
#include <stdexcept>
#include <typeinfo>

// ---- Catch2 v3-style mini harness (REQUIRE, REQUIRE_THROWS_AS, REQUIRE_NOTHROW, SECTION, TEMPLATE_TEST_CASE) ----
static int g_pass = 0;
static int g_fail = 0;

#define REQUIRE(cond) do { \
    if (cond) { g_pass += 1; } \
    else { g_fail += 1; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } \
} while (0)

#define REQUIRE_THROWS_AS(expr, ExcType) do { \
    bool _caught_as = false; \
    try { (void)(expr); } \
    catch (const ExcType&) { _caught_as = true; } \
    catch (...) {} \
    if (_caught_as) { g_pass += 1; } \
    else { g_fail += 1; std::printf("FAIL %s:%d: expected %s\n", __FILE__, __LINE__, #ExcType); } \
} while (0)

#define REQUIRE_NOTHROW(expr) do { \
    bool _threw = false; \
    try { (void)(expr); } \
    catch (...) { _threw = true; } \
    if (!_threw) { g_pass += 1; } \
    else { g_fail += 1; std::printf("FAIL %s:%d: unexpected throw\n", __FILE__, __LINE__); } \
} while (0)

#define SECTION(name) if (true)

// ---- Throwing fmt-style formatter ----
struct format_error : std::runtime_error {
    format_error(const char* msg) : std::runtime_error(msg) {}
};

std::string fmt_checked(const char* pattern, int arg) {
    std::string out;
    bool used = false;
    for (int i = 0; pattern[i] != '\0'; i += 1) {
        if (pattern[i] == '{') {
            if (pattern[i + 1] != '}') {
                throw format_error("unclosed format specifier");
            }
            if (used) {
                throw format_error("too many format placeholders");
            }
            used = true;
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%d", arg);
            out += buf;
            i += 1;
        } else {
            out.push_back(pattern[i]);
        }
    }
    return out;
}

// ---- Throwing nlohmann::json-style parser ----
struct json_parse_error : std::runtime_error {
    int pos;
    json_parse_error(const char* msg, int p) : std::runtime_error(msg), pos(p) {}
};

struct JsonVal {
    int kind; // 0=null, 1=int, 2=array
    int intVal;
    std::vector<JsonVal> items;
    JsonVal() : kind(0), intVal(0) {}
    JsonVal(const JsonVal& o) : kind(o.kind), intVal(o.intVal), items(o.items) {}
    JsonVal(JsonVal&& o) noexcept : kind(o.kind), intVal(o.intVal), items(std::move(o.items)) {}
    static JsonVal make_int(int v) { JsonVal j; j.kind = 1; j.intVal = v; return j; }
    static JsonVal make_arr() { JsonVal j; j.kind = 2; return j; }
};

struct JsonParser {
    const char* s;
    int pos;
    JsonParser(const char* str) : s(str), pos(0) {}

    void skip_ws() {
        while (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n') pos += 1;
    }

    JsonVal parse_value() {
        skip_ws();
        char c = s[pos];
        if (c == '[') {
            pos += 1;
            JsonVal arr = JsonVal::make_arr();
            skip_ws();
            if (s[pos] == ']') {
                pos += 1;
                return arr;
            }
            for (;;) {
                arr.items.push_back(parse_value());
                skip_ws();
                if (s[pos] == ',') {
                    pos += 1;
                    continue;
                }
                if (s[pos] == ']') {
                    pos += 1;
                    return arr;
                }
                throw json_parse_error("expected ',' or ']'", pos);
            }
        }
        if ((c >= '0' && c <= '9') || c == '-') {
            bool neg = false;
            if (c == '-') { neg = true; pos += 1; }
            if (s[pos] < '0' || s[pos] > '9') {
                throw json_parse_error("invalid number", pos);
            }
            int v = 0;
            while (s[pos] >= '0' && s[pos] <= '9') {
                v = v * 10 + (s[pos] - '0');
                pos += 1;
            }
            return JsonVal::make_int(neg ? -v : v);
        }
        throw json_parse_error("unexpected token", pos);
    }
};

// ---- Catch2 v3-style TEMPLATE_TEST_CASE ----
template <typename T>
void template_numeric_case() {
    T a = static_cast<T>(10);
    T b = static_cast<T>(32);
    REQUIRE((a + b) == static_cast<T>(42));
    REQUIRE(typeid(T).name()[0] != '\0');
}

int main() {
    SECTION("fmt checked formatting with exceptions") {
        REQUIRE_NOTHROW(fmt_checked("val={}", 42));
        std::string s = fmt_checked("ans={}", 42);
        REQUIRE(s == "ans=42");
        REQUIRE_THROWS_AS(fmt_checked("bad={", 1), format_error);
        REQUIRE_THROWS_AS(fmt_checked("{} {}", 1), format_error);
        // Catch via base std::runtime_error
        REQUIRE_THROWS_AS(fmt_checked("bad={", 1), std::runtime_error);
    }

    SECTION("nlohmann::json throwing parser") {
        JsonParser p1("[1, 2, [3, -4]]");
        JsonVal v = p1.parse_value();
        REQUIRE(v.kind == 2);
        REQUIRE(v.items.size() == 3);
        REQUIRE(v.items[0].intVal == 1);
        REQUIRE(v.items[2].items[1].intVal == -4);

        JsonParser p2("[1, 2");
        REQUIRE_THROWS_AS(p2.parse_value(), json_parse_error);
        JsonParser p3("nope");
        REQUIRE_THROWS_AS(p3.parse_value(), std::runtime_error);
    }

    SECTION("TEMPLATE_TEST_CASE") {
        template_numeric_case<int>();
        template_numeric_case<long>();
        template_numeric_case<double>();
    }

    std::printf("m6 gauntlet passed=%d failed=%d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
