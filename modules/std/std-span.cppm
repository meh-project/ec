export module std:span;
import :cstdint;

export namespace std {
	template<typename T>
	class span {
	private:
		T* ptr_;
		size_t len_;
	public:
		span() : ptr_(nullptr), len_(0) {}
		span(T* p, size_t n) : ptr_(p), len_(n) {}

		T* data() const { return ptr_; }
		size_t size() const { return len_; }
		bool empty() const { return len_ == 0; }

		T& operator[](size_t i) const { return ptr_[i]; }
		T& front() const { return ptr_[0]; }
		T& back() const { return ptr_[len_ - 1]; }

		T* begin() const { return ptr_; }
		T* end() const { return ptr_ + len_; }

		span<T> first(size_t count) const {
			if (count > len_) { count = len_; }
			return span<T>(ptr_, count);
		}

		span<T> last(size_t count) const {
			if (count > len_) { count = len_; }
			return span<T>(ptr_ + (len_ - count), count);
		}

		span<T> subspan(size_t offset, size_t count) const {
			if (offset > len_) { return span<T>(); }
			size_t avail = len_ - offset;
			if (count > avail) { count = avail; }
			return span<T>(ptr_ + offset, count);
		}
	};
}
