export module std;

extern "C" {
	ssize_t write(int fd, const void* buf, size_t count);
	void* malloc(size_t size);
	void free(void* ptr);
}

export namespace std {
	using i8 = int8_t;
	using u8 = uint8_t;
	using i32 = int32_t;
	using u32 = uint32_t;
	using i64 = int64_t;
	using u64 = uint64_t;
	using usize = size_t;

	usize cstr_len(const char* s) {
		usize n = 0;
		while (s[n] != 0) {
			n++;
		}
		return n;
	}

	void print_raw(const char* s) {
		write(1, s, cstr_len(s));
	}

	void println(const char* s) {
		write(1, s, cstr_len(s));
		const char nl = '\n';
		write(1, &nl, 1);
	}

	void print_int(i64 v) {
		char buf[32];
		i64 pos = 0;
		bool neg = false;
		u64 u = 0;
		if (v < 0) {
			neg = true;
			u = static_cast<u64>(-v);
		} else {
			u = static_cast<u64>(v);
		}
		if (u == 0) {
			buf[pos] = '0';
			pos++;
		} else {
			while (u > 0) {
				buf[pos] = static_cast<char>('0' + (u % 10));
				pos++;
				u = u / 10;
			}
		}
		if (neg) {
			buf[pos] = '-';
			pos++;
		}
		// Reverse in place
		i64 lo = 0;
		i64 hi = pos - 1;
		while (lo < hi) {
			char tmp = buf[lo];
			buf[lo] = buf[hi];
			buf[hi] = tmp;
			lo++;
			hi--;
		}
		write(1, buf, static_cast<usize>(pos));
	}

	void println(i64 v) {
		print_int(v);
		const char nl = '\n';
		write(1, &nl, 1);
	}

	void println(const char* label, i64 v) {
		print_raw(label);
		print_int(v);
		const char nl = '\n';
		write(1, &nl, 1);
	}

	void* alloc_bytes(usize n) {
		return malloc(n);
	}

	void free_bytes(void* p) {
		free(p);
	}
}
