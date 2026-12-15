export module std:unordered_map;
import :cstdint;
import :type_traits;
import :utility;
import :memory;
import :functional;

export namespace std {
	template<typename K, typename V>
	struct __umap_slot {
		// 0 = empty, 1 = occupied, 2 = tombstone
		unsigned char state;
		K key;
		V value;

		__umap_slot() : state(0) {}
	};

	template<typename K, typename V, typename Hash = std::hash<K>>
	class unordered_map {
	private:
		__umap_slot<K, V>* buckets_;
		size_t cap_;
		size_t len_;
		size_t used_;

		void rehash(size_t new_cap) {
			if (new_cap < 8) { new_cap = 8; }
			__umap_slot<K, V>* nb = static_cast<__umap_slot<K, V>*>(allocate_bytes(new_cap * sizeof(__umap_slot<K, V>)));
			for (size_t i = 0; i < new_cap; ++i) {
				nb[i].state = 0;
			}
			Hash hasher;
			if (buckets_ != nullptr) {
				for (size_t i = 0; i < cap_; ++i) {
					if (buckets_[i].state == 1) {
						size_t idx = hasher(buckets_[i].key) % new_cap;
						while (nb[idx].state == 1) {
							idx = (idx + 1) % new_cap;
						}
						nb[idx].state = 1;
						new (&nb[idx].key) K(std::move(buckets_[i].key));
						new (&nb[idx].value) V(std::move(buckets_[i].value));
						buckets_[i].key.~K();
						buckets_[i].value.~V();
					}
				}
				deallocate_bytes(buckets_);
			}
			buckets_ = nb;
			cap_ = new_cap;
			used_ = len_;
		}

		size_t probe_find(const K& key) const {
			if (cap_ == 0) { return 0; }
			Hash hasher;
			size_t idx = hasher(key) % cap_;
			for (size_t step = 0; step < cap_; ++step) {
				size_t pos = (idx + step) % cap_;
				if (buckets_[pos].state == 0) {
					return cap_;
				}
				if (buckets_[pos].state == 1 && buckets_[pos].key == key) {
					return pos;
				}
			}
			return cap_;
		}

	public:
		unordered_map() : buckets_(nullptr), cap_(0), len_(0), used_(0) {}

		unordered_map(const unordered_map<K, V, Hash>& other) : buckets_(nullptr), cap_(0), len_(0), used_(0) {
			if (other.cap_ > 0 && other.buckets_ != nullptr) {
				buckets_ = static_cast<__umap_slot<K, V>*>(allocate_bytes(other.cap_ * sizeof(__umap_slot<K, V>)));
				cap_ = other.cap_;
				len_ = other.len_;
				used_ = other.used_;
				for (size_t i = 0; i < cap_; ++i) {
					buckets_[i].state = other.buckets_[i].state;
					if (buckets_[i].state == 1) {
						new (&buckets_[i].key) K(other.buckets_[i].key);
						new (&buckets_[i].value) V(other.buckets_[i].value);
					}
				}
			}
		}

		unordered_map(unordered_map<K, V, Hash>&& other) noexcept : buckets_(other.buckets_), cap_(other.cap_), len_(other.len_), used_(other.used_) {
			other.buckets_ = nullptr;
			other.cap_ = 0;
			other.len_ = 0;
			other.used_ = 0;
		}

		unordered_map<K, V, Hash>& operator=(const unordered_map<K, V, Hash>& other) {
			if (this == &other) { return *this; }
			clear();
			if (buckets_ != nullptr) {
				deallocate_bytes(buckets_);
				buckets_ = nullptr;
			}
			cap_ = 0;
			if (other.cap_ > 0 && other.buckets_ != nullptr) {
				buckets_ = static_cast<__umap_slot<K, V>*>(allocate_bytes(other.cap_ * sizeof(__umap_slot<K, V>)));
				cap_ = other.cap_;
				len_ = other.len_;
				used_ = other.used_;
				for (size_t i = 0; i < cap_; ++i) {
					buckets_[i].state = other.buckets_[i].state;
					if (buckets_[i].state == 1) {
						new (&buckets_[i].key) K(other.buckets_[i].key);
						new (&buckets_[i].value) V(other.buckets_[i].value);
					}
				}
			}
			return *this;
		}

		unordered_map<K, V, Hash>& operator=(unordered_map<K, V, Hash>&& other) noexcept {
			if (this == &other) { return *this; }
			clear();
			if (buckets_ != nullptr) {
				deallocate_bytes(buckets_);
			}
			buckets_ = other.buckets_;
			cap_ = other.cap_;
			len_ = other.len_;
			used_ = other.used_;
			other.buckets_ = nullptr;
			other.cap_ = 0;
			other.len_ = 0;
			other.used_ = 0;
			return *this;
		}

		~unordered_map() {
			clear();
			if (buckets_ != nullptr) {
				deallocate_bytes(buckets_);
				buckets_ = nullptr;
			}
			cap_ = 0;
		}

		size_t size() const noexcept { return len_; }
		bool empty() const noexcept { return len_ == 0; }
		size_t bucket_count() const noexcept { return cap_; }

		void reserve(size_t n) {
			size_t want = n * 2;
			if (want > cap_) {
				rehash(want);
			}
		}

		void clear() {
			if (buckets_ != nullptr) {
				for (size_t i = 0; i < cap_; ++i) {
					if (buckets_[i].state == 1) {
						buckets_[i].key.~K();
						buckets_[i].value.~V();
					}
					buckets_[i].state = 0;
				}
			}
			len_ = 0;
			used_ = 0;
		}

		bool contains(const K& key) const {
			return probe_find(key) < cap_;
		}

		V* find(const K& key) {
			size_t pos = probe_find(key);
			if (pos < cap_) {
				return &buckets_[pos].value;
			}
			return nullptr;
		}

		const V* find(const K& key) const {
			size_t pos = probe_find(key);
			if (pos < cap_) {
				return &buckets_[pos].value;
			}
			return nullptr;
		}

		bool insert(const K& key, const V& val) {
			if (cap_ == 0 || (used_ + 1) * 10 >= cap_ * 7) {
				rehash(cap_ == 0 ? 16 : cap_ * 2);
			}
			Hash hasher;
			size_t idx = hasher(key) % cap_;
			size_t first_tomb = cap_;
			for (size_t step = 0; step < cap_; ++step) {
				size_t pos = (idx + step) % cap_;
				if (buckets_[pos].state == 0) {
					size_t target = first_tomb < cap_ ? first_tomb : pos;
					if (buckets_[target].state == 0) { used_ += 1; }
					buckets_[target].state = 1;
					new (&buckets_[target].key) K(key);
					new (&buckets_[target].value) V(val);
					len_ += 1;
					return true;
				}
				if (buckets_[pos].state == 1 && buckets_[pos].key == key) {
					return false;
				}
				if (buckets_[pos].state == 2 && first_tomb == cap_) {
					first_tomb = pos;
				}
			}
			return false;
		}

		V& operator[](const K& key) {
			if (cap_ == 0 || (used_ + 1) * 10 >= cap_ * 7) {
				rehash(cap_ == 0 ? 16 : cap_ * 2);
			}
			Hash hasher;
			size_t idx = hasher(key) % cap_;
			size_t first_tomb = cap_;
			for (size_t step = 0; step < cap_; ++step) {
				size_t pos = (idx + step) % cap_;
				if (buckets_[pos].state == 0) {
					size_t target = first_tomb < cap_ ? first_tomb : pos;
					if (buckets_[target].state == 0) { used_ += 1; }
					buckets_[target].state = 1;
					new (&buckets_[target].key) K(key);
					new (&buckets_[target].value) V();
					len_ += 1;
					return buckets_[target].value;
				}
				if (buckets_[pos].state == 1 && buckets_[pos].key == key) {
					return buckets_[pos].value;
				}
				if (buckets_[pos].state == 2 && first_tomb == cap_) {
					first_tomb = pos;
				}
			}
			return buckets_[0].value;
		}

		bool erase(const K& key) {
			size_t pos = probe_find(key);
			if (pos >= cap_) { return false; }
			buckets_[pos].key.~K();
			buckets_[pos].value.~V();
			buckets_[pos].state = 2;
			len_ -= 1;
			return true;
		}
	};
}
