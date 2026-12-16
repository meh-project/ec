#include <iostream>
#include <cstdio>
#include <cstring>

namespace std {

ostream& ostream::put(char c) {
	write(fd_, &c, 1);
	return *this;
}

ostream& ostream::write_str(const char* s, size_t n) {
	if (s != nullptr && n > 0) {
		write(fd_, s, n);
	}
	return *this;
}

ostream& ostream::flush() {
	return *this;
}

ostream& ostream::write_cstr(const char* s) {
	if (s != nullptr) {
		size_t n = std::strlen(s);
		if (n > 0) {
			write(fd_, s, n);
		}
	}
	return *this;
}

ostream& ostream::write_bool(bool v) {
	if (v) {
		write(fd_, "true", 4);
	} else {
		write(fd_, "false", 5);
	}
	return *this;
}

ostream& ostream::write_i64(int64_t val) {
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
		buf[pos] = '0';
		pos -= 1;
	} else {
		while (u > 0) {
			buf[pos] = static_cast<char>('0' + (u % 10));
			u /= 10;
			pos -= 1;
		}
	}
	if (neg) {
		buf[pos] = '-';
		pos -= 1;
	}
	write(fd_, &buf[pos + 1], static_cast<size_t>(31 - pos));
	return *this;
}

ostream& ostream::write_u64(uint64_t val) {
	char buf[32];
	int pos = 31;
	if (val == 0) {
		buf[pos] = '0';
		pos -= 1;
	} else {
		while (val > 0) {
			buf[pos] = static_cast<char>('0' + (val % 10));
			val /= 10;
			pos -= 1;
		}
	}
	write(fd_, &buf[pos + 1], static_cast<size_t>(31 - pos));
	return *this;
}

ostream& ostream::write_f64(double val) {
	char buf[64];
	int n = snprintf(buf, sizeof(buf), "%g", val);
	if (n > 0) {
		write(fd_, buf, static_cast<size_t>(n));
	}
	return *this;
}

ostream& endl(ostream& os) {
	os.put('\n');
	return os.flush();
}

ostream& flush(ostream& os) {
	return os.flush();
}

static int g_cout_fd = 1;
static int g_cerr_fd = 2;
static int g_clog_fd = 2;

ostream& _ecxx_cout() {
	return *reinterpret_cast<ostream*>(&g_cout_fd);
}

ostream& _ecxx_cerr() {
	return *reinterpret_cast<ostream*>(&g_cerr_fd);
}

ostream& _ecxx_clog() {
	return *reinterpret_cast<ostream*>(&g_clog_fd);
}

} // namespace std
