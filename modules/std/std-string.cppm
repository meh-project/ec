export module std:string;
import :cstdint;
import :memory;
import :string_view;

export namespace std {
	class string {
	private:
		char* data_;
		size_t len_;
		size_t cap_;

		void grow_for(size_t need) {
			if (need <= cap_) {
				return;
			}
			size_t next_cap = cap_ > 0 ? cap_ * 2 : 16;
			while (next_cap < need) {
				next_cap *= 2;
			}
			char* buf = static_cast<char*>(allocate_bytes(next_cap + 1));
			if (data_ != nullptr && len_ > 0) {
				copy_bytes(buf, data_, len_);
			}
			buf[len_] = 0;
			if (data_ != nullptr) {
				deallocate_bytes(data_);
			}
			data_ = buf;
			cap_ = next_cap;
		}
	public:
		string() : data_(nullptr), len_(0), cap_(0) {}

		string(const char* s, size_t n) : data_(nullptr), len_(0), cap_(0) {
			if (n > 0) {
				grow_for(n);
				copy_bytes(data_, s, n);
				len_ = n;
				data_[len_] = 0;
			}
		}

		string(const char* s) : data_(nullptr), len_(0), cap_(0) {
			size_t n = cstr_len(s);
			if (n > 0) {
				grow_for(n);
				copy_bytes(data_, s, n);
				len_ = n;
				data_[len_] = 0;
			}
		}

		string(const string_view& sv) : data_(nullptr), len_(0), cap_(0) {
			size_t n = sv.size();
			if (n > 0) {
				grow_for(n);
				copy_bytes(data_, sv.data(), n);
				len_ = n;
				data_[len_] = 0;
			}
		}

		string(const string& other) : data_(nullptr), len_(0), cap_(0) {
			if (other.len_ > 0) {
				grow_for(other.len_);
				copy_bytes(data_, other.data_, other.len_);
				len_ = other.len_;
				data_[len_] = 0;
			}
		}

		string(string&& other) noexcept : data_(other.data_), len_(other.len_), cap_(other.cap_) {
			other.data_ = nullptr;
			other.len_ = 0;
			other.cap_ = 0;
		}

		~string() {
			if (data_ != nullptr) {
				deallocate_bytes(data_);
				data_ = nullptr;
			}
			len_ = 0;
			cap_ = 0;
		}

		string& operator=(const string& other) {
			if (this == &other) {
				return *this;
			}
			len_ = 0;
			if (other.len_ > 0) {
				grow_for(other.len_);
				copy_bytes(data_, other.data_, other.len_);
				len_ = other.len_;
				data_[len_] = 0;
			} else if (data_ != nullptr) {
				data_[0] = 0;
			}
			return *this;
		}

		string& operator=(string&& other) noexcept {
			if (this == &other) {
				return *this;
			}
			if (data_ != nullptr) {
				deallocate_bytes(data_);
			}
			data_ = other.data_;
			len_ = other.len_;
			cap_ = other.cap_;
			other.data_ = nullptr;
			other.len_ = 0;
			other.cap_ = 0;
			return *this;
		}

		const char* data() const { return data_ != nullptr ? data_ : ""; }
		const char* c_str() const { return data_ != nullptr ? data_ : ""; }
		size_t size() const { return len_; }
		size_t length() const { return len_; }
		size_t capacity() const { return cap_; }
		bool empty() const { return len_ == 0; }

		void reserve(size_t new_cap) {
			grow_for(new_cap);
		}

		void clear() {
			len_ = 0;
			if (data_ != nullptr) {
				data_[0] = 0;
			}
		}

		void push_back(char ch) {
			grow_for(len_ + 1);
			data_[len_] = ch;
			len_ += 1;
			data_[len_] = 0;
		}

		void append(const char* s, size_t n) {
			if (n == 0) {
				return;
			}
			grow_for(len_ + n);
			copy_bytes(data_ + len_, s, n);
			len_ += n;
			data_[len_] = 0;
		}

		void append(const char* s) {
			append(s, cstr_len(s));
		}

		void append(const string& other) {
			append(other.data(), other.size());
		}

		void append(const string_view& sv) {
			append(sv.data(), sv.size());
		}

		char& operator[](size_t i) { return data_[i]; }
		char operator[](size_t i) const { return data_[i]; }

		string& operator+=(const char* s) {
			append(s);
			return *this;
		}

		string& operator+=(const string& other) {
			append(other);
			return *this;
		}

		string& operator+=(char ch) {
			push_back(ch);
			return *this;
		}

		char* begin() { return data_; }
		char* end() { return data_ + len_; }
		const char* begin() const { return data_; }
		const char* end() const { return data_ + len_; }

		string_view view() const {
			return string_view(data(), len_);
		}
	};

	string operator+(const string& a, const string& b) {
		string out;
		out.reserve(a.size() + b.size());
		out.append(a);
		out.append(b);
		return out;
	}

	string operator+(const string& a, const char* b) {
		size_t bn = cstr_len(b);
		string out;
		out.reserve(a.size() + bn);
		out.append(a);
		out.append(b, bn);
		return out;
	}

	bool operator==(const string& a, const string& b) {
		if (a.size() != b.size()) {
			return false;
		}
		if (a.size() == 0) {
			return true;
		}
		return compare_bytes(a.data(), b.data(), a.size()) == 0;
	}

	bool operator==(const string& a, const char* b) {
		size_t bn = cstr_len(b);
		if (a.size() != bn) {
			return false;
		}
		if (bn == 0) {
			return true;
		}
		return compare_bytes(a.data(), b, bn) == 0;
	}

	bool operator!=(const string& a, const string& b) {
		return !(a == b);
	}

	bool operator!=(const string& a, const char* b) {
		return !(a == b);
	}

	bool operator<(const string& a, const string& b) {
		size_t n = a.size() < b.size() ? a.size() : b.size();
		if (n > 0) {
			int cmp = compare_bytes(a.data(), b.data(), n);
			if (cmp != 0) { return cmp < 0; }
		}
		return a.size() < b.size();
	}
}
