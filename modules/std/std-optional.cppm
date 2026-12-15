export module std:optional;
import :cstdint;
import :type_traits;

export namespace std {
	struct nullopt_t {
		int tag;
	};

	constexpr nullopt_t nullopt{0};

	template<typename T>
	class optional {
	private:
		alignas(T) char storage_[sizeof(T)];
		bool engaged_;

		T* ptr() {
			return reinterpret_cast<T*>(storage_);
		}
		const T* ptr() const {
			return reinterpret_cast<const T*>(storage_);
		}
	public:
		optional() : engaged_(false) {}
		optional(nullopt_t) : engaged_(false) {}

		optional(const T& val) : engaged_(true) {
			new (storage_) T(val);
		}

		optional(T&& val) : engaged_(true) {
			new (storage_) T(std::move(val));
		}

		optional(const optional<T>& other) : engaged_(other.engaged_) {
			if (engaged_) {
				new (storage_) T(*other.ptr());
			}
		}

		optional(optional<T>&& other) : engaged_(other.engaged_) {
			if (engaged_) {
				new (storage_) T(std::move(*other.ptr()));
				other.reset();
			}
		}

		~optional() {
			reset();
		}

		optional<T>& operator=(const optional<T>& other) {
			if (this != &other) {
				reset();
				if (other.engaged_) {
					new (storage_) T(*other.ptr());
					engaged_ = true;
				}
			}
			return *this;
		}

		optional<T>& operator=(optional<T>&& other) {
			if (this != &other) {
				reset();
				if (other.engaged_) {
					new (storage_) T(std::move(*other.ptr()));
					engaged_ = true;
					other.reset();
				}
			}
			return *this;
		}

		void reset() {
			if (engaged_) {
				if constexpr (!is_trivially_destructible_v<T>) {
					ptr()->~T();
				}
				engaged_ = false;
			}
		}

		template<typename... Args>
		T& emplace(Args&&... args) {
			reset();
			new (storage_) T(std::forward<Args>(args)...);
			engaged_ = true;
			return *ptr();
		}

		bool has_value() const { return engaged_; }

		T& value() { return *ptr(); }
		const T& value() const { return *ptr(); }

		T value_or(const T& fallback) const {
			if (engaged_) {
				return *ptr();
			}
			return fallback;
		}

		T& operator*() { return *ptr(); }
		const T& operator*() const { return *ptr(); }
		T* operator->() { return ptr(); }
		const T* operator->() const { return ptr(); }
	};
}
