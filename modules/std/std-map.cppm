export module std:map;
import :cstdint;
import :type_traits;
import :utility;
import :memory;

export namespace std {
	template<typename K, typename V>
	class map {
	private:
		pair<K, V>* data_;
		size_t len_;
		size_t cap_;

		void grow(size_t min_cap) {
			size_t next_cap = cap_ == 0 ? 8 : cap_ * 2;
			if (next_cap < min_cap) { next_cap = min_cap; }
			pair<K, V>* next_buf = static_cast<pair<K, V>*>(allocate_bytes(next_cap * sizeof(pair<K, V>)));
			for (size_t i = 0; i < len_; ++i) {
				new (&next_buf[i]) pair<K, V>(data_[i].first, data_[i].second);
				data_[i].~pair<K, V>();
			}
			if (data_ != nullptr) {
				deallocate_bytes(data_);
			}
			data_ = next_buf;
			cap_ = next_cap;
		}

		size_t lower_bound_idx(const K& key) const {
			size_t lo = 0;
			size_t hi = len_;
			while (lo < hi) {
				size_t mid = lo + (hi - lo) / 2;
				if (data_[mid].first < key) {
					lo = mid + 1;
				} else {
					hi = mid;
				}
			}
			return lo;
		}

	public:
		map() : data_(nullptr), len_(0), cap_(0) {}

		map(const map<K, V>& other) : data_(nullptr), len_(0), cap_(0) {
			if (other.len_ > 0) {
				grow(other.len_);
				for (size_t i = 0; i < other.len_; ++i) {
					new (&data_[i]) pair<K, V>(other.data_[i].first, other.data_[i].second);
				}
				len_ = other.len_;
			}
		}

		map(map<K, V>&& other) noexcept : data_(other.data_), len_(other.len_), cap_(other.cap_) {
			other.data_ = nullptr;
			other.len_ = 0;
			other.cap_ = 0;
		}

		map<K, V>& operator=(const map<K, V>& other) {
			if (this == &other) { return *this; }
			clear();
			if (other.len_ > cap_) {
				grow(other.len_);
			}
			for (size_t i = 0; i < other.len_; ++i) {
				new (&data_[i]) pair<K, V>(other.data_[i].first, other.data_[i].second);
			}
			len_ = other.len_;
			return *this;
		}

		map<K, V>& operator=(map<K, V>&& other) noexcept {
			if (this == &other) { return *this; }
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
			return *this;
		}

		~map() {
			clear();
			if (data_ != nullptr) {
				deallocate_bytes(data_);
				data_ = nullptr;
			}
			cap_ = 0;
		}

		size_t size() const noexcept { return len_; }
		bool empty() const noexcept { return len_ == 0; }

		void clear() {
			for (size_t i = 0; i < len_; ++i) {
				data_[i].~pair<K, V>();
			}
			len_ = 0;
		}

		pair<K, V>* begin() { return data_; }
		pair<K, V>* end() { return data_ + len_; }
		const pair<K, V>* begin() const { return data_; }
		const pair<K, V>* end() const { return data_ + len_; }

		pair<K, V>* find(const K& key) {
			size_t idx = lower_bound_idx(key);
			if (idx < len_ && !(key < data_[idx].first) && !(data_[idx].first < key)) {
				return &data_[idx];
			}
			return end();
		}

		const pair<K, V>* find(const K& key) const {
			size_t idx = lower_bound_idx(key);
			if (idx < len_ && !(key < data_[idx].first) && !(data_[idx].first < key)) {
				return &data_[idx];
			}
			return end();
		}

		bool contains(const K& key) const {
			return find(key) != end();
		}

		bool insert(const K& key, const V& val) {
			size_t idx = lower_bound_idx(key);
			if (idx < len_ && !(key < data_[idx].first) && !(data_[idx].first < key)) {
				return false;
			}
			if (len_ == cap_) {
				grow(len_ + 1);
			}
			for (size_t i = len_; i > idx; --i) {
				new (&data_[i]) pair<K, V>(data_[i - 1].first, data_[i - 1].second);
				data_[i - 1].~pair<K, V>();
			}
			new (&data_[idx]) pair<K, V>(key, val);
			len_ += 1;
			return true;
		}

		V& operator[](const K& key) {
			size_t idx = lower_bound_idx(key);
			if (idx < len_ && !(key < data_[idx].first) && !(data_[idx].first < key)) {
				return data_[idx].second;
			}
			if (len_ == cap_) {
				grow(len_ + 1);
			}
			for (size_t i = len_; i > idx; --i) {
				new (&data_[i]) pair<K, V>(data_[i - 1].first, data_[i - 1].second);
				data_[i - 1].~pair<K, V>();
			}
			new (&data_[idx]) pair<K, V>(key, V());
			len_ += 1;
			return data_[idx].second;
		}

		bool erase(const K& key) {
			size_t idx = lower_bound_idx(key);
			if (idx >= len_ || key < data_[idx].first || data_[idx].first < key) {
				return false;
			}
			data_[idx].~pair<K, V>();
			for (size_t i = idx; i + 1 < len_; ++i) {
				new (&data_[i]) pair<K, V>(data_[i + 1].first, data_[i + 1].second);
				data_[i + 1].~pair<K, V>();
			}
			len_ -= 1;
			return true;
		}
	};
}
