export module std:io;
import :cstdint;
import :memory;
import :string_view;
import :string;

export namespace std {
	void print(const char* s) {
		size_t n = cstr_len(s);
		if (n > 0) {
			write_stdout(s, n);
		}
	}

	void print(const string_view& sv) {
		if (sv.size() > 0) {
			write_stdout(sv.data(), sv.size());
		}
	}

	void print(const string& s) {
		if (s.size() > 0) {
			write_stdout(s.data(), s.size());
		}
	}

	void print(int64_t val) {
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
		write_stdout(&buf[pos + 1], static_cast<size_t>(31 - pos));
	}

	void print(int val) {
		print(static_cast<int64_t>(val));
	}

	void print(uint64_t val) {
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
		write_stdout(&buf[pos + 1], static_cast<size_t>(31 - pos));
	}

	void print(bool v) {
		if (v) {
			write_stdout("true", 4);
		} else {
			write_stdout("false", 5);
		}
	}

	void println() {
		char nl = 10;
		write_stdout(&nl, 1);
	}

	void println(const char* s) {
		print(s);
		println();
	}

	void println(const string_view& sv) {
		print(sv);
		println();
	}

	void println(const string& s) {
		print(s);
		println();
	}

	void println(int64_t val) {
		print(val);
		println();
	}

	void println(int val) {
		print(val);
		println();
	}

	void println(uint64_t val) {
		print(val);
		println();
	}

	void println(bool v) {
		print(v);
		println();
	}

	template<typename T, typename U, typename... Rest>
	void print(const T& first, const U& second, const Rest&... rest) {
		print(first);
		print(second, rest...);
	}

	template<typename T, typename U, typename... Rest>
	void println(const T& first, const U& second, const Rest&... rest) {
		print(first);
		println(second, rest...);
	}
}
