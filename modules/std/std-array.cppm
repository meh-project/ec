export module std:array;
import :cstdint;

export namespace std {
	template<typename T, size_t N>
	struct array {
		T elems_[N];

		constexpr size_t size() const { return N; }
		constexpr bool empty() const { return N == 0; }

		T* data() { return elems_; }
		const T* data() const { return elems_; }

		T& operator[](size_t i) { return elems_[i]; }
		const T& operator[](size_t i) const { return elems_[i]; }

		T& front() { return elems_[0]; }
		const T& front() const { return elems_[0]; }

		T& back() { return elems_[N - 1]; }
		const T& back() const { return elems_[N - 1]; }

		T* begin() { return elems_; }
		T* end() { return elems_ + N; }
		const T* begin() const { return elems_; }
		const T* end() const { return elems_ + N; }

		void fill(const T& val) {
			for (size_t i = 0; i < N; ++i) {
				elems_[i] = val;
			}
		}
	};
}
