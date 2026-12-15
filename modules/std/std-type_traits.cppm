export module std:type_traits;
import :cstdint;

export namespace std {
	template<typename T, typename U>
	struct is_same {
		static constexpr bool value = false;
	};
	template<typename T>
	struct is_same<T, T> {
		static constexpr bool value = true;
	};
	template<typename T, typename U>
	constexpr bool is_same_v = is_same<T, U>::value;

	template<typename T>
	struct is_integral {
		static constexpr bool value = __is_integral<T>;
	};
	template<typename T>
	constexpr bool is_integral_v = __is_integral<T>;

	template<typename T>
	struct is_floating_point {
		static constexpr bool value = __is_floating_point<T>;
	};
	template<typename T>
	constexpr bool is_floating_point_v = __is_floating_point<T>;

	template<typename T>
	struct is_pointer {
		static constexpr bool value = __is_pointer<T>;
	};
	template<typename T>
	constexpr bool is_pointer_v = __is_pointer<T>;

	template<typename T>
	struct is_reference {
		static constexpr bool value = __is_reference<T>;
	};
	template<typename T>
	constexpr bool is_reference_v = __is_reference<T>;

	template<typename T>
	struct is_const {
		static constexpr bool value = __is_const<T>;
	};
	template<typename T>
	constexpr bool is_const_v = __is_const<T>;

	template<typename T>
	struct is_trivially_destructible {
		static constexpr bool value = __is_trivially_destructible<T>;
	};
	template<typename T>
	constexpr bool is_trivially_destructible_v = __is_trivially_destructible<T>;

	template<typename T>
	struct remove_reference {
		using type = T;
	};
	template<typename T>
	struct remove_reference<T&> {
		using type = T;
	};
	template<typename T>
	struct remove_reference<T&&> {
		using type = T;
	};
	template<typename T>
	using remove_reference_t = typename remove_reference<T>::type;

	template<typename T>
	struct remove_const {
		using type = T;
	};
	template<typename T>
	struct remove_const<const T> {
		using type = T;
	};
	template<typename T>
	using remove_const_t = typename remove_const<T>::type;

	template<typename T>
	using remove_cvref_t = remove_const_t<remove_reference_t<T>>;

	template<bool B, typename T, typename F>
	struct conditional {
		using type = T;
	};
	template<typename T, typename F>
	struct conditional<false, T, F> {
		using type = F;
	};
	template<bool B, typename T, typename F>
	using conditional_t = typename conditional<B, T, F>::type;

	template<typename T>
	constexpr T&& forward(remove_reference_t<T>& t) {
		return static_cast<T&&>(t);
	}

	template<typename T>
	constexpr T&& forward(remove_reference_t<T>&& t) {
		return static_cast<T&&>(t);
	}

	// Core concepts
	template<typename T, typename U>
	concept same_as = is_same_v<T, U>;

	template<typename T>
	concept integral = is_integral_v<T>;

	template<typename T>
	concept floating_point = is_floating_point_v<T>;

	template<typename T>
	concept trivially_destructible = is_trivially_destructible_v<T>;
}
