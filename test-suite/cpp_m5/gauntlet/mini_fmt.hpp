#ifndef MINI_FMT_HPP
#define MINI_FMT_HPP

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include <type_traits>
#include <string_view>
#include <string>
#include <vector>

#ifndef FMT_EXCEPTIONS
#define FMT_EXCEPTIONS 0
#endif

#if FMT_EXCEPTIONS
#error "Expected FMT_EXCEPTIONS=0 under -fno-runtime"
#endif

namespace fmt {
	enum { is_utf8_enabled = 1 };

	template<typename T>
	constexpr auto min_of(T a, T b) -> T {
		return a < b ? a : b;
	}

	template<typename T>
	constexpr auto max_of(T a, T b) -> T {
		return a > b ? a : b;
	}

	namespace detail {
		inline std::string stringify(int64_t v) {
			char buf[32];
			int n = std::snprintf(buf, sizeof(buf), "%lld", v);
			if (n <= 0) { return std::string(""); }
			return std::string(buf, static_cast<std::size_t>(n));
		}

		inline std::string stringify(int v) {
			return stringify(static_cast<int64_t>(v));
		}

		inline std::string stringify(bool v) {
			return v ? std::string("true") : std::string("false");
		}

		inline std::string stringify(const char* s) {
			return s ? std::string(s) : std::string("");
		}

		inline std::string stringify(const std::string& s) {
			return s;
		}

		inline std::string stringify(const std::string_view& sv) {
			return std::string(sv);
		}

		inline void collect_args(std::vector<std::string>&) {}

		template<typename Head, typename... Tail>
		void collect_args(std::vector<std::string>& out, const Head& h, const Tail&... tail) {
			out.push_back(stringify(h));
			collect_args(out, tail...);
		}

		inline std::string render(const std::string_view& pattern, const std::vector<std::string>& args) {
			std::string out;
			std::size_t idx = 0;
			std::size_t i = 0;
			std::size_t n = pattern.size();
			while (i < n) {
				if (pattern[i] == '{' && i + 1 < n && pattern[i + 1] == '}') {
					if (idx < args.size()) {
						out.append(args[idx]);
					}
					idx += 1;
					i += 2;
				} else if (pattern[i] == '{' && i + 1 < n && pattern[i + 1] == '{') {
					out.push_back('{');
					i += 2;
				} else if (pattern[i] == '}' && i + 1 < n && pattern[i + 1] == '}') {
					out.push_back('}');
					i += 2;
				} else {
					out.push_back(pattern[i]);
					i += 1;
				}
			}
			return out;
		}
	}

	template<typename... Args>
	auto format(const char* pattern, const Args&... args) -> std::string {
		std::vector<std::string> parts;
		::fmt::detail::collect_args(parts, args...);
		return ::fmt::detail::render(std::string_view(pattern), parts);
	}
}

#endif
