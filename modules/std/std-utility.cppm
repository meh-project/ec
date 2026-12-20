export module std:utility;
import :cstdint;
import :type_traits;

export namespace std {
	template<typename T>
	void swap(T& a, T& b) {
		T tmp = std::move(a);
		a = std::move(b);
		b = std::move(tmp);
	}

	template<typename T, typename U = T>
	T exchange(T& obj, U&& new_val) {
		T old_val = std::move(obj);
		obj = std::forward<U>(new_val);
		return old_val;
	}

	template<typename T, typename U>
	struct pair {
		T first;
		U second;

		pair() {}
		pair(const T& a, const U& b) : first(a), second(b) {}

		bool operator==(const pair<T, U>& rhs) const {
			return first == rhs.first && second == rhs.second;
		}
		bool operator!=(const pair<T, U>& rhs) const {
			return !(first == rhs.first && second == rhs.second);
		}
	};

	template<typename T, typename U>
	pair<T, U> make_pair(T a, U b) {
		return pair<T, U>(a, b);
	}

	// Recursive variadic tuple<Args...>
	template<typename... Args>
	struct tuple {
		static constexpr size_t size_value = 0;
	};

	template<typename Head, typename... Tail>
	struct tuple<Head, Tail...> {
		static constexpr size_t size_value = 1 + sizeof...(Tail);
		Head head;
		tuple<Tail...> tail;

		tuple() {}
		tuple(Head h, Tail... rest) : head(h), tail(rest...) {}
	};

	template<size_t I, typename Tuple>
	struct tuple_get;

	template<typename Head, typename... Tail>
	struct tuple_get<0, tuple<Head, Tail...>> {
		static Head& apply(tuple<Head, Tail...>& t) {
			return t.head;
		}
		static const Head& apply_const(const tuple<Head, Tail...>& t) {
			return t.head;
		}
	};

	template<size_t I, typename Head, typename... Tail>
	struct tuple_get<I, tuple<Head, Tail...>> {
		static auto& apply(tuple<Head, Tail...>& t) {
			return tuple_get<I - 1, tuple<Tail...>>::apply(t.tail);
		}
		static const auto& apply_const(const tuple<Head, Tail...>& t) {
			return tuple_get<I - 1, tuple<Tail...>>::apply_const(t.tail);
		}
	};

	template<size_t I, typename... Args>
	auto& get(tuple<Args...>& t) {
		return tuple_get<I, tuple<Args...>>::apply(t);
	}

	template<size_t I, typename... Args>
	const auto& get(const tuple<Args...>& t) {
		return tuple_get<I, tuple<Args...>>::apply_const(t);
	}

	[[noreturn]] inline void unreachable() {
		__builtin_unreachable();
	}

	template<typename Enum>
	constexpr __underlying_type(Enum) to_underlying(Enum e) noexcept {
		return static_cast<__underlying_type(Enum)>(e);
	}
}
