export module std:algorithm;
import :cstdint;
import :utility;

export namespace std {
	template<typename T>
	constexpr T min(T a, T b) {
		return b < a ? b : a;
	}

	template<typename T>
	constexpr T max(T a, T b) {
		return a < b ? b : a;
	}

	template<typename T>
	constexpr T clamp(T v, T lo, T hi) {
		if (v < lo) { return lo; }
		if (hi < v) { return hi; }
		return v;
	}

	template<typename T>
	T* find(T* first, T* last, const T& val) {
		for (T* it = first; it != last; ++it) {
			if (*it == val) {
				return it;
			}
		}
		return last;
	}

	template<typename T>
	size_t count(const T* first, const T* last, const T& val) {
		size_t n = 0;
		for (const T* it = first; it != last; ++it) {
			if (*it == val) {
				n += 1;
			}
		}
		return n;
	}

	template<typename T>
	void fill(T* first, T* last, const T& val) {
		for (T* it = first; it != last; ++it) {
			*it = val;
		}
	}

	template<typename T>
	T* copy(const T* first, const T* last, T* dst) {
		for (const T* it = first; it != last; ++it) {
			*dst = *it;
			++dst;
		}
		return dst;
	}

	template<typename T>
	void reverse(T* first, T* last) {
		if (first == last) { return; }
		--last;
		while (first < last) {
			std::swap(*first, *last);
			++first;
			--last;
		}
	}

	template<typename T>
	void sort(T* first, T* last) {
		if (first == last) { return; }
		for (T* i = first + 1; i < last; ++i) {
			T key = std::move(*i);
			T* j = i;
			while (j > first && key < *(j - 1)) {
				*j = std::move(*(j - 1));
				--j;
			}
			*j = std::move(key);
		}
	}
}
