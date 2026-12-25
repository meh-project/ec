#include <cstddef>
#include <cstdint>
#include <cstdlib>

extern "C" {
void* __ecxx_rtti_find(const void* cur_ti, void* cur_ptr, const void* dst_ti);

uintptr_t _Unwind_GetIP(void* ctx);
const uint8_t* _Unwind_GetLanguageSpecificData(void* ctx);
uintptr_t _Unwind_GetRegionStart(void* ctx);
void _Unwind_SetGR(void* ctx, int reg, uintptr_t val);
void _Unwind_SetIP(void* ctx, uintptr_t val);
void _Unwind_DeleteException(void* exc_hdr);

// POSIX thread-local storage via pthread_key_t (works on macOS, Linux, FreeBSD)
#ifndef _WIN32
typedef unsigned long __ecxx_pthread_key_t;
int pthread_key_create(__ecxx_pthread_key_t* key, void (*destructor)(void*));
void* pthread_getspecific(__ecxx_pthread_key_t key);
int pthread_setspecific(__ecxx_pthread_key_t key, const void* value);
int sched_yield();
#endif
}

namespace {

static constexpr uint64_t kEcxxExcClass = 0x45435858432b2b00ULL; // "ECXXC++\0"
static constexpr size_t kEcxxHeaderSize = 80;

static constexpr int kUA_SEARCH_PHASE  = 1;
static constexpr int kUA_FORCE_UNWIND  = 8;

static constexpr int kURC_HANDLER_FOUND   = 6;
static constexpr int kURC_INSTALL_CONTEXT = 7;
static constexpr int kURC_CONTINUE_UNWIND = 8;

struct _EcxxExceptionHeader {
	uint64_t exception_class;              // +0
	void (*exception_cleanup)(int, void*); // +8
	uint64_t private_1;                    // +16
	uint64_t private_2;                    // +24
	const void* tinfo;                     // +32
	void (*dtor)(void*);                   // +40
	void* adjusted_ptr;                    // +48
	int64_t handler_count;                 // +56 (>0 active, <0 rethrown)
	_EcxxExceptionHeader* next_exception;  // +64
	uint64_t reserved;                     // +72
};

struct __cxa_eh_globals {
	_EcxxExceptionHeader* caughtExceptions;
	unsigned int uncaughtExceptions;
	void* foreignException;
};

#ifndef _WIN32
static __ecxx_pthread_key_t g_eh_key = 0;
static int g_eh_key_state = 0; // 0=uninit, 1=initing, 2=ready

static void destroy_eh_globals(void* p) {
	if (p) {
		std::free(p);
	}
}
#else
static __cxa_eh_globals g_fallback_globals = {nullptr, 0, nullptr};
#endif

static uint64_t read_uleb128(const uint8_t** pp) {
	const uint8_t* p = *pp;
	uint64_t res = 0;
	unsigned shift = 0;
	for (;;) {
		uint8_t b = *p;
		p += 1;
		if (shift < 64) {
			res |= static_cast<uint64_t>(b & 0x7fU) << shift;
		}
		if ((b & 0x80U) == 0) {
			break;
		}
		shift += 7;
	}
	*pp = p;
	return res;
}

static int64_t read_sleb128(const uint8_t** pp) {
	const uint8_t* p = *pp;
	uint64_t res = 0;
	unsigned shift = 0;
	uint8_t b = 0;
	for (;;) {
		b = *p;
		p += 1;
		if (shift < 64) {
			res |= static_cast<uint64_t>(b & 0x7fU) << shift;
		}
		shift += 7;
		if ((b & 0x80U) == 0) {
			break;
		}
	}
	if (shift < 64 && (b & 0x40U) != 0) {
		res |= (~0ULL) << shift;
	}
	*pp = p;
	return static_cast<int64_t>(res);
}

static int install_context(void* ctx, void* exc_hdr, int64_t sel, uintptr_t fn_start, uint64_t lp_off) {
	// DWARF reg 0 = x0 (ARM64) / rax (AMD64), reg 1 = x1 (ARM64) / rdx (AMD64)
	_Unwind_SetGR(ctx, 0, reinterpret_cast<uintptr_t>(exc_hdr));
	_Unwind_SetGR(ctx, 1, static_cast<uintptr_t>(sel));
	_Unwind_SetIP(ctx, fn_start + static_cast<uintptr_t>(lp_off));
	return kURC_INSTALL_CONTEXT;
}

} // namespace

extern "C" void* __cxa_get_globals() {
#ifndef _WIN32
	if (__atomic_load_n(&g_eh_key_state, 2) != 2) {
		int expected = 0;
		if (__atomic_compare_exchange_n(&g_eh_key_state, &expected, 1, false, 4, 2)) {
			pthread_key_create(&g_eh_key, destroy_eh_globals);
			__atomic_store_n(&g_eh_key_state, 2, 3);
		} else {
			while (__atomic_load_n(&g_eh_key_state, 2) != 2) {
				sched_yield();
			}
		}
	}
	void* p = pthread_getspecific(g_eh_key);
	if (!p) {
		p = std::calloc(1, sizeof(__cxa_eh_globals));
		pthread_setspecific(g_eh_key, p);
	}
	return p;
#else
	return &g_fallback_globals;
#endif
}

extern "C" unsigned int __ecxx_uncaught_exceptions() {
	__cxa_eh_globals* g = static_cast<__cxa_eh_globals*>(__cxa_get_globals());
	return g ? g->uncaughtExceptions : 0U;
}

extern "C" void* __cxa_allocate_exception(size_t thrown_size) {
	uint8_t* raw = static_cast<uint8_t*>(std::calloc(1, kEcxxHeaderSize + thrown_size));
	if (!raw) {
		std::abort();
	}
	return raw + kEcxxHeaderSize;
}

extern "C" void __cxa_free_exception(void* obj) {
	if (!obj) {
		return;
	}
	uint8_t* raw = static_cast<uint8_t*>(obj) - kEcxxHeaderSize;
	std::free(raw);
}

extern "C" void* __cxa_begin_catch(void* exc_hdr) {
	_EcxxExceptionHeader* hdr = static_cast<_EcxxExceptionHeader*>(exc_hdr);
	__cxa_eh_globals* g = static_cast<__cxa_eh_globals*>(__cxa_get_globals());
	if (g->uncaughtExceptions > 0) {
		g->uncaughtExceptions -= 1;
	}
	if (hdr->exception_class != kEcxxExcClass) {
		// Foreign exception: do not access fields past the 32-byte _Unwind_Exception header
		g->foreignException = exc_hdr;
		return exc_hdr;
	}
	int64_t count = hdr->handler_count;
	if (count < 0) {
		count = -count + 1;
	} else {
		count += 1;
	}
	hdr->handler_count = count;
	if (count == 1) {
		hdr->next_exception = g->caughtExceptions;
		g->caughtExceptions = hdr;
	}
	return hdr->adjusted_ptr;
}

extern "C" void __cxa_end_catch() {
	__cxa_eh_globals* g = static_cast<__cxa_eh_globals*>(__cxa_get_globals());
	if (g->foreignException) {
		void* fe = g->foreignException;
		g->foreignException = nullptr;
		_Unwind_DeleteException(fe);
		return;
	}
	_EcxxExceptionHeader* hdr = g->caughtExceptions;
	if (!hdr) {
		return;
	}
	int64_t count = hdr->handler_count;
	if (count < 0) {
		// Rethrown via __cxa_rethrow: decrement active handler count without destroying
		count = -count - 1;
		if (count == 0) {
			g->caughtExceptions = hdr->next_exception;
			hdr->next_exception = nullptr;
			hdr->handler_count = 0;
		} else {
			hdr->handler_count = -count;
		}
		return;
	}
	count -= 1;
	hdr->handler_count = count;
	if (count > 0) {
		return;
	}
	g->caughtExceptions = hdr->next_exception;
	hdr->next_exception = nullptr;
	if (hdr->dtor) {
		void* obj = reinterpret_cast<uint8_t*>(hdr) + kEcxxHeaderSize;
		hdr->dtor(obj);
	}
	std::free(hdr);
}

extern "C" int __ecxx_personality_v0(
	int version,
	int actions,
	uint64_t exc_class,
	void* exc_hdr,
	void* ctx
) {
	(void)version;
	const uint8_t* lsda = _Unwind_GetLanguageSpecificData(ctx);
	if (!lsda) {
		return kURC_CONTINUE_UNWIND;
	}
	uintptr_t fn_start = _Unwind_GetRegionStart(ctx);
	uintptr_t ip = _Unwind_GetIP(ctx);
	if (ip <= fn_start) {
		return kURC_CONTINUE_UNWIND;
	}
	uint64_t rel_ip = static_cast<uint64_t>(ip - fn_start - 1);

	const uint8_t* p = lsda;
	uint8_t lp_start_enc = *p++;
	if (lp_start_enc != 0xffU) {
		// Unexpected non-omit LPStart
		return kURC_CONTINUE_UNWIND;
	}
	uint8_t ttype_enc = *p++;
	const uint8_t* ttype_end = nullptr;
	if (ttype_enc != 0xffU) {
		uint64_t ttype_off = read_uleb128(&p);
		ttype_end = p + ttype_off;
	}

	uint8_t cs_enc = *p++;
	(void)cs_enc;
	uint64_t cs_len = read_uleb128(&p);
	const uint8_t* cs_end = p + cs_len;
	const uint8_t* act_table = cs_end;

	uint64_t found_lp = 0;
	uint64_t found_act = 0;
	bool found_cs = false;

	while (p < cs_end) {
		uint64_t cs_start = read_uleb128(&p);
		uint64_t cs_size = read_uleb128(&p);
		uint64_t cs_lp = read_uleb128(&p);
		uint64_t cs_act = read_uleb128(&p);
		if (rel_ip >= cs_start && rel_ip < cs_start + cs_size) {
			found_lp = cs_lp;
			found_act = cs_act;
			found_cs = true;
			break;
		}
	}

	if (!found_cs || found_lp == 0) {
		return kURC_CONTINUE_UNWIND;
	}

	// Cleanup-only landing pad (action == 0)
	if (found_act == 0) {
		if ((actions & kUA_SEARCH_PHASE) != 0) {
			return kURC_CONTINUE_UNWIND;
		}
		return install_context(ctx, exc_hdr, 0, fn_start, found_lp);
	}

	const uint8_t* ap = act_table + (found_act - 1);
	int64_t matched_sel = 0;
	void* matched_ptr = nullptr;
	bool has_cleanup = false;

	_EcxxExceptionHeader* hdr = static_cast<_EcxxExceptionHeader*>(exc_hdr);

	for (;;) {
		int64_t ti_idx = read_sleb128(&ap);
		const uint8_t* disp_pos = ap;
		int64_t next_delta = read_sleb128(&ap);

		if (ti_idx == 0) {
			has_cleanup = true;
		} else if (ti_idx > 0 && (actions & kUA_FORCE_UNWIND) == 0 && ttype_end != nullptr) {
			const void* const* slot = reinterpret_cast<const void* const*>(
				ttype_end - static_cast<size_t>(ti_idx) * sizeof(void*)
			);
			const void* catch_ti = *slot;
			if (!catch_ti) {
				// catch(...)
				matched_sel = ti_idx;
				matched_ptr = reinterpret_cast<uint8_t*>(exc_hdr) + kEcxxHeaderSize;
				break;
			}
			if (exc_class == kEcxxExcClass) {
				void* obj_ptr = reinterpret_cast<uint8_t*>(exc_hdr) + kEcxxHeaderSize;
				void* adj = __ecxx_rtti_find(hdr->tinfo, obj_ptr, catch_ti);
				if (adj != nullptr) {
					matched_sel = ti_idx;
					matched_ptr = adj;
					break;
				}
			}
		}

		if (next_delta == 0) {
			break;
		}
		ap = disp_pos + next_delta;
	}

	if (matched_sel != 0) {
		if ((actions & kUA_SEARCH_PHASE) != 0) {
			return kURC_HANDLER_FOUND;
		}
		if (exc_class == kEcxxExcClass) {
			hdr->adjusted_ptr = matched_ptr;
		}
		return install_context(ctx, exc_hdr, matched_sel, fn_start, found_lp);
	}

	if (has_cleanup) {
		if ((actions & kUA_SEARCH_PHASE) != 0) {
			return kURC_CONTINUE_UNWIND;
		}
		return install_context(ctx, exc_hdr, 0, fn_start, found_lp);
	}

	return kURC_CONTINUE_UNWIND;
}
