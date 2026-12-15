export module std:vector;
import :cstdint;
import :type_traits;
import :memory;

export namespace std {
	template<typename T>
	class vector {
	private:
		T* data_;
		size_t len_;
		size_t cap_;

		void grow(size_t min_cap) {
			size_t next_cap = cap_ == 0 ? 8 : cap_ * 2;
			if (next_cap < min_cap) {
				next_cap = min_cap;
			}
			T* next_buf = static_cast<T*>(allocate_bytes(next_cap * sizeof(T)));
			for (size_t i = 0; i < len_; ++i) {
				new (&next_buf[i]) T(std::move(data_[i]));
				if constexpr (!is_trivially_destructible_v<T>) {
					data_[i].~T();
				}
			}
			if (data_ != nullptr) {
				deallocate_bytes(data_);
			}
			data_ = next_buf;
			cap_ = next_cap;
		}
	public:
		vector() : data_(nullptr), len_(0), cap_(0) {}

		vector(vector<T>&& other) : data_(other.data_), len_(other.len_), cap_(other.cap_) {
			other.data_ = nullptr;
			other.len_ = 0;
			other.cap_ = 0;
		}

		vector(const vector<T>& other) : data_(nullptr), len_(0), cap_(0) {
			if (other.len_ > 0) {
				reserve(other.len_);
				for (size_t i = 0; i < other.len_; ++i) {
					push_back(other.data_[i]);
				}
			}
		}

		~vector() {
			clear();
			if (data_ != nullptr) {
				deallocate_bytes(data_);
				data_ = nullptr;
			}
			cap_ = 0;
		}

		vector<T>& operator=(const vector<T>& other) {
			if (this != &other) {
				clear();
				if (other.len_ > cap_) {
					grow(other.len_);
				}
				for (size_t i = 0; i < other.len_; ++i) {
					new (&data_[i]) T(other.data_[i]);
				}
				len_ = other.len_;
			}
			return *this;
		}

		vector<T>& operator=(vector<T>&& other) {
			if (this != &other) {
				clear();
				if (data_ != nullptr) {
					deallocate_bytes(data_);
				}
				data_ = other.data_;
				len_ = other.len_;
				cap_ = other.cap_;
				other.data_ = nullptr;
				other.len_ = 0;
				other.cap_ = 0;
			}
			return *this;
		}

		size_t size() const { return len_; }
		size_t capacity() const { return cap_; }
		bool empty() const { return len_ == 0; }

		T* data() { return data_; }
		const T* data() const { return data_; }

		T& operator[](size_t i) { return data_[i]; }
		const T& operator[](size_t i) const { return data_[i]; }

		T& front() { return data_[0]; }
		const T& front() const { return data_[0]; }
		T& back() { return data_[len_ - 1]; }
		const T& back() const { return data_[len_ - 1]; }

		T* begin() { return data_; }
		T* end() { return data_ + len_; }
		const T* begin() const { return data_; }
		const T* end() const { return data_ + len_; }

		void reserve(size_t new_cap) {
			if (new_cap > cap_) {
				grow(new_cap);
			}
		}

		void clear() {
			if constexpr (!is_trivially_destructible_v<T>) {
				for (size_t i = 0; i < len_; ++i) {
					data_[i].~T();
				}
			}
			len_ = 0;
		}

		void push_back(const T& val) {
			if (len_ == cap_) {
				T tmp(val);
				grow(len_ + 1);
				new (&data_[len_]) T(std::move(tmp));
			} else {
				new (&data_[len_]) T(val);
			}
			len_ += 1;
		}

		void push_back(T&& val) {
			if (len_ == cap_) {
				T tmp(std::move(val));
				grow(len_ + 1);
				new (&data_[len_]) T(std::move(tmp));
			} else {
				new (&data_[len_]) T(std::move(val));
			}
			len_ += 1;
		}

		template<typename... Args>
		T& emplace_back(Args&&... args) {
			if (len_ == cap_) {
				T tmp(std::forward<Args>(args)...);
				grow(len_ + 1);
				new (&data_[len_]) T(std::move(tmp));
			} else {
				new (&data_[len_]) T(std::forward<Args>(args)...);
			}
			len_ += 1;
			return data_[len_ - 1];
		}

		void pop_back() {
			if (len_ > 0) {
				len_ -= 1;
				if constexpr (!is_trivially_destructible_v<T>) {
					data_[len_].~T();
				}
			}
		}
	};
}
