export module std:format;
import :cstdint;
import :type_traits;
import :memory;
import :string_view;
import :string;
import :vector;

export namespace std {
	inline string to_string(int64_t val) {
		char buf[32];
		int pos = 31;
		bool neg = false;
		uint64_t u = 0;
		if (val < 0) {
			neg = true;
			u = static_cast<uint64_t>(-(val + 1)) + 1;
		} else {
			u = static_cast<uint64_t>(val);
		}
		if (u == 0) {
			buf[pos] = 48;
			pos -= 1;
		} else {
			while (u > 0) {
				buf[pos] = static_cast<char>(48 + (u % 10));
				u /= 10;
				pos -= 1;
			}
		}
		if (neg) {
			buf[pos] = 45;
			pos -= 1;
		}
		return string(&buf[pos + 1], static_cast<size_t>(31 - pos));
	}

	inline string to_string(int val) {
		return to_string(static_cast<int64_t>(val));
	}

	inline string to_string(uint64_t val) {
		char buf[32];
		int pos = 31;
		if (val == 0) {
			buf[pos] = 48;
			pos -= 1;
		} else {
			while (val > 0) {
				buf[pos] = static_cast<char>(48 + (val % 10));
				val /= 10;
				pos -= 1;
			}
		}
		return string(&buf[pos + 1], static_cast<size_t>(31 - pos));
	}

	inline string to_string(bool v) {
		return v ? string("true") : string("false");
	}

	inline string to_string(const char* s) {
		if (s == nullptr) { return string(""); }
		return string(s);
	}

	inline string to_string(const string_view& sv) {
		return string(sv);
	}

	inline string to_string(const string& s) {
		return s;
	}

	inline void __format_collect(vector<string>& out) {}

	template<typename Head, typename... Tail>
	void __format_collect(vector<string>& out, const Head& h, const Tail&... rest) {
		out.push_back(to_string(h));
		__format_collect(out, rest...);
	}

	inline string __format_apply(const char* fmt, size_t n, const vector<string>& parts) {
		string res;
		size_t arg_idx = 0;
		size_t i = 0;
		while (i < n) {
			if (fmt[i] == '{' && i + 1 < n && fmt[i + 1] == '{') {
				res.push_back('{');
				i += 2;
			} else if (fmt[i] == '}' && i + 1 < n && fmt[i + 1] == '}') {
				res.push_back('}');
				i += 2;
			} else if (fmt[i] == '{' && i + 1 < n && fmt[i + 1] == '}') {
				if (arg_idx < parts.size()) {
					res.append(parts[arg_idx]);
					arg_idx += 1;
				}
				i += 2;
			} else {
				res.push_back(fmt[i]);
				i += 1;
			}
		}
		return res;
	}

	template<typename... Args>
	string format(const char* fmt, const Args&... args) {
		vector<string> parts;
		__format_collect(parts, args...);
		return __format_apply(fmt, cstr_len(fmt), parts);
	}

	template<typename... Args>
	string format(const string_view& fmt, const Args&... args) {
		vector<string> parts;
		__format_collect(parts, args...);
		return __format_apply(fmt.data(), fmt.size(), parts);
	}
}
