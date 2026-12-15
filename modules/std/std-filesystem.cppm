export module std:filesystem;
import :cstdint;
import :utility;
import :memory;
import :string_view;
import :string;

extern "C" {
	int access(const char* path, int mode);
	int mkdir(const char* path, unsigned int mode);
	int unlink(const char* path);
	int rmdir(const char* path);
	int rename(const char* oldpath, const char* newpath);
	void* fopen(const char* path, const char* mode);
	int fclose(void* fp);
	unsigned long fread(void* ptr, unsigned long size, unsigned long nmemb, void* fp);
	unsigned long fwrite(const void* ptr, unsigned long size, unsigned long nmemb, void* fp);
	int fseek(void* fp, long offset, int whence);
	long ftell(void* fp);
}

export namespace std {
	namespace filesystem {
		class path {
		private:
			std::string raw_;

		public:
			path() : raw_() {}
			path(const path& other) : raw_(other.raw_) {}
			path(path&& other) noexcept : raw_(std::move(other.raw_)) {}
			path(const char* s) : raw_(s) {}
			path(const std::string& s) : raw_(s) {}
			path(const std::string_view& sv) : raw_(sv) {}
			~path() = default;

			path& operator=(const path& other) {
				raw_ = other.raw_;
				return *this;
			}

			path& operator=(path&& other) noexcept {
				raw_ = std::move(other.raw_);
				return *this;
			}

			const char* c_str() const noexcept { return raw_.c_str(); }
			const std::string& native() const noexcept { return raw_; }
			std::string string() const { return raw_; }
			bool empty() const noexcept { return raw_.empty(); }

			path operator/(const path& rhs) const {
				if (raw_.empty()) { return rhs; }
				if (rhs.raw_.empty()) { return *this; }
				std::string out = raw_;
				if (out[out.size() - 1] != '/') {
					out.push_back('/');
				}
				out.append(rhs.raw_);
				return path(out);
			}

			path operator/(const char* rhs) const {
				return *this / path(rhs);
			}

			path filename() const {
				size_t n = raw_.size();
				size_t last = n;
				for (size_t i = 0; i < n; ++i) {
					if (raw_[i] == '/') { last = i; }
				}
				if (last == n) { return *this; }
				return path(std::string(raw_.data() + last + 1, n - last - 1));
			}

			path extension() const {
				path fn = filename();
				const std::string& s = fn.native();
				size_t n = s.size();
				size_t dot = n;
				for (size_t i = 1; i < n; ++i) {
					if (s[i] == '.') { dot = i; }
				}
				if (dot == n) { return path(""); }
				return path(std::string(s.data() + dot, n - dot));
			}

			path parent_path() const {
				size_t n = raw_.size();
				size_t last = n;
				for (size_t i = 0; i < n; ++i) {
					if (raw_[i] == '/') { last = i; }
				}
				if (last == n) { return path(""); }
				if (last == 0) { return path("/"); }
				return path(std::string(raw_.data(), last));
			}

			bool operator==(const path& rhs) const {
				return raw_ == rhs.raw_;
			}

			bool operator!=(const path& rhs) const {
				return !(raw_ == rhs.raw_);
			}
		};

		inline bool exists(const path& p) noexcept {
			return access(p.c_str(), 0) == 0;
		}

		inline bool create_directory(const path& p) noexcept {
			return mkdir(p.c_str(), 493U) == 0;
		}

		inline bool remove(const path& p) noexcept {
			if (unlink(p.c_str()) == 0) { return true; }
			return rmdir(p.c_str()) == 0;
		}

		inline bool rename_path(const path& from, const path& to) noexcept {
			return rename(from.c_str(), to.c_str()) == 0;
		}

		inline bool write_file(const path& p, const std::string_view& data) {
			void* fp = fopen(p.c_str(), "wb");
			if (fp == nullptr) { return false; }
			size_t written = 0;
			if (data.size() > 0) {
				written = fwrite(data.data(), 1, data.size(), fp);
			}
			fclose(fp);
			return written == data.size();
		}

		inline std::string read_file(const path& p) {
			void* fp = fopen(p.c_str(), "rb");
			if (fp == nullptr) { return std::string(""); }
			fseek(fp, 0, 2);
			long sz = ftell(fp);
			fseek(fp, 0, 0);
			if (sz <= 0) {
				fclose(fp);
				return std::string("");
			}
			char* buf = static_cast<char*>(std::allocate_bytes(static_cast<size_t>(sz)));
			size_t got = fread(buf, 1, static_cast<size_t>(sz), fp);
			fclose(fp);
			std::string out(buf, got);
			std::deallocate_bytes(buf);
			return out;
		}
	}
}
