export module std:functional;
import :cstdint;
import :type_traits;
import :utility;
import :memory;
import :string_view;
import :string;

export namespace std {
	template<typename R, typename... Args>
	struct __fn_base {
		virtual ~__fn_base() {}
		virtual R invoke(Args... args) = 0;
		virtual __fn_base<R, Args...>* clone() const = 0;
	};

	template<typename F, typename R, typename... Args>
	struct __fn_model : public __fn_base<R, Args...> {
		F fn_;

		__fn_model(const F& f) : fn_(f) {}
		~__fn_model() override {}

		R invoke(Args... args) override {
			return fn_(args...);
		}

		__fn_base<R, Args...>* clone() const override {
			return new __fn_model<F, R, Args...>(fn_);
		}
	};

	template<typename Sig>
	class function;

	template<typename R, typename... Args>
	class function<R(Args...)> {
	private:
		__fn_base<R, Args...>* ptr_;

	public:
		function() noexcept : ptr_(nullptr) {}

		template<typename F>
		function(const F& f) : ptr_(new __fn_model<F, R, Args...>(f)) {}

		function(const function<R(Args...)>& other) : ptr_(nullptr) {
			if (other.ptr_ != nullptr) {
				ptr_ = other.ptr_->clone();
			}
		}

		function(function<R(Args...)>&& other) noexcept : ptr_(other.ptr_) {
			other.ptr_ = nullptr;
		}

		~function() {
			if (ptr_ != nullptr) {
				delete ptr_;
				ptr_ = nullptr;
			}
		}

		function<R(Args...)>& operator=(const function<R(Args...)>& other) {
			if (this != &other) {
				if (ptr_ != nullptr) {
					delete ptr_;
					ptr_ = nullptr;
				}
				if (other.ptr_ != nullptr) {
					ptr_ = other.ptr_->clone();
				}
			}
			return *this;
		}

		function<R(Args...)>& operator=(function<R(Args...)>&& other) noexcept {
			if (this != &other) {
				if (ptr_ != nullptr) {
					delete ptr_;
				}
				ptr_ = other.ptr_;
				other.ptr_ = nullptr;
			}
			return *this;
		}

		bool valid() const noexcept { return ptr_ != nullptr; }

		R operator()(Args... args) const {
			return ptr_->invoke(args...);
		}
	};

	// Default FNV-1a hashing helpers
	inline size_t __fnv1a_bytes(const char* p, size_t n) noexcept {
		size_t h = 14695981039346656037UL;
		for (size_t i = 0; i < n; ++i) {
			h = (h ^ static_cast<size_t>(static_cast<unsigned char>(p[i]))) * 1099511628211UL;
		}
		return h;
	}

	template<typename T>
	struct hash {
		size_t operator()(const T& v) const noexcept {
			return static_cast<size_t>(v) * 11400714819323198485UL;
		}
	};

	template<>
	struct hash<std::string_view> {
		size_t operator()(const std::string_view& sv) const noexcept {
			return __fnv1a_bytes(sv.data(), sv.size());
		}
	};

	template<>
	struct hash<std::string> {
		size_t operator()(const std::string& s) const noexcept {
			return __fnv1a_bytes(s.data(), s.size());
		}
	};

	template<>
	struct hash<const char*> {
		size_t operator()(const char* s) const noexcept {
			if (s == nullptr) { return 0; }
			return __fnv1a_bytes(s, cstr_len(s));
		}
	};
}
