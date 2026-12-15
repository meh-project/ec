export module std:string_view;
import :cstdint;
import :memory;

export namespace std {
	class string_view {
	private:
		const char* ptr_;
		size_t len_;
	public:
		string_view() : ptr_(nullptr), len_(0) {}
		string_view(const char* s) : ptr_(s), len_(cstr_len(s)) {}
		string_view(const char* s, size_t n) : ptr_(s), len_(n) {}

		const char* data() const { return ptr_; }
		size_t size() const { return len_; }
		size_t length() const { return len_; }
		bool empty() const { return len_ == 0; }

		char operator[](size_t i) const { return ptr_[i]; }
		const char* begin() const { return ptr_; }
		const char* end() const { return ptr_ + len_; }

		string_view substr(size_t pos, size_t count) const {
			if (pos >= len_) {
				return string_view(ptr_ + len_, 0);
			}
			size_t avail = len_ - pos;
			if (count > avail) {
				count = avail;
			}
			return string_view(ptr_ + pos, count);
		}
	};

	bool operator==(const string_view& a, const string_view& b) {
		if (a.size() != b.size()) {
			return false;
		}
		if (a.size() == 0) {
			return true;
		}
		return compare_bytes(a.data(), b.data(), a.size()) == 0;
	}

	bool operator!=(const string_view& a, const string_view& b) {
		return !(a == b);
	}
}
