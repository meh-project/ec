#include <cstddef>
#include <cstdint>
#include <cstdlib>

// Compiled with -fexceptions so libunwind has FDEs to unwind out of __cxa_throw and __cxa_rethrow.

extern "C" {
void* __cxa_get_globals();
int _Unwind_RaiseException(void* exc_hdr);
}

namespace {

static constexpr uint64_t kEcxxExcClass = 0x45435858432b2b00ULL; // "ECXXC++\0"
static constexpr size_t kEcxxHeaderSize = 80;

struct _EcxxExceptionHeader {
	uint64_t exception_class;
	void (*exception_cleanup)(int, void*);
	uint64_t private_1;
	uint64_t private_2;
	const void* tinfo;
	void (*dtor)(void*);
	void* adjusted_ptr;
	int64_t handler_count;
	_EcxxExceptionHeader* next_exception;
	uint64_t reserved;
};

struct __cxa_eh_globals {
	_EcxxExceptionHeader* caughtExceptions;
	unsigned int uncaughtExceptions;
};

static void ecxx_exception_cleanup(int reason, void* exc_hdr) {
	(void)reason;
	if (!exc_hdr) {
		return;
	}
	_EcxxExceptionHeader* hdr = static_cast<_EcxxExceptionHeader*>(exc_hdr);
	if (hdr->dtor) {
		void* obj = reinterpret_cast<uint8_t*>(hdr) + kEcxxHeaderSize;
		hdr->dtor(obj);
	}
	std::free(hdr);
}

} // namespace

extern "C" void __cxa_throw(void* obj, const void* tinfo, void (*dtor)(void*)) {
	_EcxxExceptionHeader* hdr = reinterpret_cast<_EcxxExceptionHeader*>(
		static_cast<uint8_t*>(obj) - kEcxxHeaderSize
	);
	hdr->exception_class = kEcxxExcClass;
	hdr->exception_cleanup = ecxx_exception_cleanup;
	hdr->tinfo = tinfo;
	hdr->dtor = dtor;
	hdr->adjusted_ptr = obj;
	hdr->handler_count = 0;
	hdr->next_exception = nullptr;

	__cxa_eh_globals* g = static_cast<__cxa_eh_globals*>(__cxa_get_globals());
	if (g) {
		g->uncaughtExceptions += 1;
	}
	_Unwind_RaiseException(hdr);
	std::abort();
}

extern "C" void __cxa_rethrow() {
	__cxa_eh_globals* g = static_cast<__cxa_eh_globals*>(__cxa_get_globals());
	_EcxxExceptionHeader* hdr = g ? g->caughtExceptions : nullptr;
	if (!hdr) {
		std::abort();
	}
	if (hdr->handler_count > 0) {
		hdr->handler_count = -hdr->handler_count;
	} else if (hdr->handler_count == 0) {
		hdr->handler_count = -1;
	}
	g->uncaughtExceptions += 1;
	_Unwind_RaiseException(hdr);
	std::abort();
}
