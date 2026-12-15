export module std:memory;
import :cstdint;
import :type_traits;

extern "C" {
	void* malloc(unsigned long n);
	void free(void* p);
	void* memcpy(void* dst, const void* src, unsigned long n);
	void* memmove(void* dst, const void* src, unsigned long n);
	void* memset(void* dst, int c, unsigned long n);
	int memcmp(const void* a, const void* b, unsigned long n);
	long write(int fd, const void* buf, unsigned long n);
	[[noreturn]] void _exit(int status);
}

export namespace std {
	void* allocate_bytes(size_t n) {
		return malloc(n);
	}

	void deallocate_bytes(void* p) {
		free(p);
	}

	void* copy_bytes(void* dst, const void* src, size_t n) {
		return memcpy(dst, src, n);
	}

	void* move_bytes(void* dst, const void* src, size_t n) {
		return memmove(dst, src, n);
	}

	void* fill_bytes(void* dst, int c, size_t n) {
		return memset(dst, c, n);
	}

	int compare_bytes(const void* a, const void* b, size_t n) {
		return memcmp(a, b, n);
	}

	size_t cstr_len(const char* s) {
		if (s == nullptr) {
			return 0;
		}
		size_t n = 0;
		while (s[n] != 0) {
			n += 1;
		}
		return n;
	}

	void write_stdout(const void* buf, size_t n) {
		write(1, buf, n);
	}

	[[noreturn]] void exit(int code) {
		_exit(code);
	}

	template<typename T>
	class unique_ptr {
	private:
		T* ptr_;
	public:
		unique_ptr() : ptr_(nullptr) {}
		unique_ptr(T* p) : ptr_(p) {}

		unique_ptr(const unique_ptr<T>&) = delete;
		unique_ptr<T>& operator=(const unique_ptr<T>&) = delete;

		unique_ptr(unique_ptr<T>&& other) : ptr_(other.ptr_) {
			other.ptr_ = nullptr;
		}

		unique_ptr<T>& operator=(unique_ptr<T>&& other) {
			if (this != &other) {
				if (ptr_ != nullptr) {
					delete ptr_;
				}
				ptr_ = other.ptr_;
				other.ptr_ = nullptr;
			}
			return *this;
		}

		~unique_ptr() {
			if (ptr_ != nullptr) {
				delete ptr_;
				ptr_ = nullptr;
			}
		}

		T* get() const { return ptr_; }
		bool has_value() const { return ptr_ != nullptr; }

		T& operator*() const { return *ptr_; }
		T* operator->() const { return ptr_; }

		T* release() {
			T* p = ptr_;
			ptr_ = nullptr;
			return p;
		}

		void reset(T* p = nullptr) {
			if (ptr_ != p) {
				T* old = ptr_;
				ptr_ = p;
				if (old != nullptr) {
					delete old;
				}
			}
		}
	};

	template<typename T, typename... Args>
	unique_ptr<T> make_unique(Args&&... args) {
		return unique_ptr<T>(new T(std::forward<Args>(args)...));
	}
}
