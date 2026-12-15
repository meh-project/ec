export module std:thread;
import :cstdint;
import :utility;
import :memory;

extern "C" {
	int pthread_mutex_init(void* mutex, const void* attr);
	int pthread_mutex_destroy(void* mutex);
	int pthread_mutex_lock(void* mutex);
	int pthread_mutex_trylock(void* mutex);
	int pthread_mutex_unlock(void* mutex);
	int pthread_create(void** thread, const void* attr, void* (*start_routine)(void*), void* arg);
	int pthread_join(void* thread, void** retval);
	int pthread_detach(void* thread);
}

export namespace std {
	class mutex {
	private:
		alignas(8) unsigned char storage_[64];

	public:
		mutex() noexcept {
			pthread_mutex_init(storage_, nullptr);
		}

		~mutex() {
			pthread_mutex_destroy(storage_);
		}

		mutex(const mutex&) = delete;
		mutex& operator=(const mutex&) = delete;

		void lock() noexcept {
			pthread_mutex_lock(storage_);
		}

		bool try_lock() noexcept {
			return pthread_mutex_trylock(storage_) == 0;
		}

		void unlock() noexcept {
			pthread_mutex_unlock(storage_);
		}
	};

	template<typename Mutex>
	class lock_guard {
	private:
		Mutex& m_;

	public:
		explicit lock_guard(Mutex& m) : m_(m) {
			m_.lock();
		}

		~lock_guard() {
			m_.unlock();
		}

		lock_guard(const lock_guard<Mutex>&) = delete;
		lock_guard<Mutex>& operator=(const lock_guard<Mutex>&) = delete;
	};

	struct __thread_task_base {
		virtual ~__thread_task_base() {}
		virtual void run() = 0;
	};

	template<typename F>
	struct __thread_task : public __thread_task_base {
		F fn_;

		__thread_task(const F& f) : fn_(f) {}
		~__thread_task() override {}

		void run() override {
			fn_();
		}
	};
}

extern "C" void* __ecp_pthread_trampoline(void* arg) {
	std::__thread_task_base* task = static_cast<std::__thread_task_base*>(arg);
	task->run();
	delete task;
	return nullptr;
}

export namespace std {
	struct __thread_ops {
		static int spawn(void** handle, __thread_task_base* task) noexcept {
			return pthread_create(handle, nullptr, __ecp_pthread_trampoline, task);
		}
		static void join(void* handle) noexcept {
			pthread_join(handle, nullptr);
		}
		static void detach(void* handle) noexcept {
			pthread_detach(handle);
		}
	};

	class thread {
	private:
		void* handle_;
		bool joinable_;

	public:
		thread() noexcept : handle_(nullptr), joinable_(false) {}

		template<typename F>
		explicit thread(const F& fn) : handle_(nullptr), joinable_(false) {
			__thread_task_base* task = new __thread_task<F>(fn);
			if (__thread_ops::spawn(&handle_, task) == 0) {
				joinable_ = true;
			} else {
				delete task;
			}
		}

		thread(const thread&) = delete;
		thread& operator=(const thread&) = delete;

		thread(thread&& other) noexcept : handle_(other.handle_), joinable_(other.joinable_) {
			other.handle_ = nullptr;
			other.joinable_ = false;
		}

		thread& operator=(thread&& other) noexcept {
			if (this != &other) {
				if (joinable_) {
					join();
				}
				handle_ = other.handle_;
				joinable_ = other.joinable_;
				other.handle_ = nullptr;
				other.joinable_ = false;
			}
			return *this;
		}

		~thread() {
			if (joinable_) {
				join();
			}
		}

		bool joinable() const noexcept { return joinable_; }

		void join() {
			if (joinable_) {
				__thread_ops::join(handle_);
				handle_ = nullptr;
				joinable_ = false;
			}
		}

		void detach() {
			if (joinable_) {
				__thread_ops::detach(handle_);
				handle_ = nullptr;
				joinable_ = false;
			}
		}
	};
}
