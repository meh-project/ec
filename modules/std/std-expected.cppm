export module std:expected;
import :cstdint;
import :type_traits;

export namespace std {
	template<typename E>
	class unexpected {
	private:
		E err_;
	public:
		unexpected(const E& e) : err_(e) {}
		unexpected(E&& e) : err_(std::move(e)) {}

		E& error() { return err_; }
		const E& error() const { return err_; }
	};

	template<typename T, typename E>
	class expected {
	private:
		alignas(T) char val_buf_[sizeof(T)];
		alignas(E) char err_buf_[sizeof(E)];
		bool ok_;

		T* val_ptr() { return reinterpret_cast<T*>(val_buf_); }
		const T* val_ptr() const { return reinterpret_cast<const T*>(val_buf_); }
		E* err_ptr() { return reinterpret_cast<E*>(err_buf_); }
		const E* err_ptr() const { return reinterpret_cast<const E*>(err_buf_); }
	public:
		expected(const T& v) : ok_(true) {
			new (val_buf_) T(v);
		}

		expected(T&& v) : ok_(true) {
			new (val_buf_) T(std::move(v));
		}

		expected(const unexpected<E>& u) : ok_(false) {
			new (err_buf_) E(u.error());
		}

		expected(unexpected<E>&& u) : ok_(false) {
			new (err_buf_) E(std::move(u.error()));
		}

		expected(const expected<T, E>& other) : ok_(other.ok_) {
			if (ok_) {
				new (val_buf_) T(*other.val_ptr());
			} else {
				new (err_buf_) E(*other.err_ptr());
			}
		}

		expected(expected<T, E>&& other) : ok_(other.ok_) {
			if (ok_) {
				new (val_buf_) T(std::move(*other.val_ptr()));
			} else {
				new (err_buf_) E(std::move(*other.err_ptr()));
			}
		}

		~expected() {
			destroy_active();
		}

		expected<T, E>& operator=(const expected<T, E>& other) {
			if (this != &other) {
				destroy_active();
				ok_ = other.ok_;
				if (ok_) {
					new (val_buf_) T(*other.val_ptr());
				} else {
					new (err_buf_) E(*other.err_ptr());
				}
			}
			return *this;
		}

		expected<T, E>& operator=(expected<T, E>&& other) {
			if (this != &other) {
				destroy_active();
				ok_ = other.ok_;
				if (ok_) {
					new (val_buf_) T(std::move(*other.val_ptr()));
				} else {
					new (err_buf_) E(std::move(*other.err_ptr()));
				}
			}
			return *this;
		}

	private:
		void destroy_active() {
			if (ok_) {
				if constexpr (!is_trivially_destructible_v<T>) {
					val_ptr()->~T();
				}
			} else {
				if constexpr (!is_trivially_destructible_v<E>) {
					err_ptr()->~E();
				}
			}
		}

	public:

		bool has_value() const { return ok_; }

		T& value() { return *val_ptr(); }
		const T& value() const { return *val_ptr(); }

		T value_or(const T& fallback) const {
			if (ok_) {
				return *val_ptr();
			}
			return fallback;
		}

		E& error() { return *err_ptr(); }
		const E& error() const { return *err_ptr(); }

		T& operator*() { return *val_ptr(); }
		const T& operator*() const { return *val_ptr(); }
		T* operator->() { return val_ptr(); }
		const T* operator->() const { return val_ptr(); }
	};
}
