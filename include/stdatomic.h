#ifndef _EC_STDATOMIC_H
#define _EC_STDATOMIC_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef enum memory_order {
	memory_order_relaxed,
	memory_order_consume,
	memory_order_acquire,
	memory_order_release,
	memory_order_acq_rel,
	memory_order_seq_cst
} memory_order;

typedef _Atomic(_Bool) atomic_bool;
typedef _Atomic(char) atomic_char;
typedef _Atomic(signed char) atomic_schar;
typedef _Atomic(unsigned char) atomic_uchar;
typedef _Atomic(short) atomic_short;
typedef _Atomic(unsigned short) atomic_ushort;
typedef _Atomic(int) atomic_int;
typedef _Atomic(unsigned int) atomic_uint;
typedef _Atomic(long) atomic_long;
typedef _Atomic(unsigned long) atomic_ulong;
typedef _Atomic(long long) atomic_llong;
typedef _Atomic(unsigned long long) atomic_ullong;
typedef _Atomic(intptr_t) atomic_intptr_t;
typedef _Atomic(uintptr_t) atomic_uintptr_t;
typedef _Atomic(size_t) atomic_size_t;
typedef _Atomic(ptrdiff_t) atomic_ptrdiff_t;
typedef _Atomic(intmax_t) atomic_intmax_t;
typedef _Atomic(uintmax_t) atomic_uintmax_t;
typedef _Atomic(wchar_t) atomic_wchar_t;
#define _EC_ATOMIC_TYPEDEF(T) typedef _Atomic(T) atomic_##T
_EC_ATOMIC_TYPEDEF(int_least8_t);
_EC_ATOMIC_TYPEDEF(uint_least8_t);
_EC_ATOMIC_TYPEDEF(int_least16_t);
_EC_ATOMIC_TYPEDEF(uint_least16_t);
_EC_ATOMIC_TYPEDEF(int_least32_t);
_EC_ATOMIC_TYPEDEF(uint_least32_t);
_EC_ATOMIC_TYPEDEF(int_least64_t);
_EC_ATOMIC_TYPEDEF(uint_least64_t);
_EC_ATOMIC_TYPEDEF(int_fast8_t);
_EC_ATOMIC_TYPEDEF(uint_fast8_t);
_EC_ATOMIC_TYPEDEF(int_fast16_t);
_EC_ATOMIC_TYPEDEF(uint_fast16_t);
_EC_ATOMIC_TYPEDEF(int_fast32_t);
_EC_ATOMIC_TYPEDEF(uint_fast32_t);
_EC_ATOMIC_TYPEDEF(int_fast64_t);
_EC_ATOMIC_TYPEDEF(uint_fast64_t);
#undef _EC_ATOMIC_TYPEDEF

typedef struct atomic_flag {
	_Atomic(unsigned char) _val;
} atomic_flag;

#define ATOMIC_FLAG_INIT { 0 }
#define ATOMIC_VAR_INIT(v) (v)
#define atomic_init(p, v) (*(p) = (v))

#define atomic_thread_fence(mo) __atomic_thread_fence(mo)
#define atomic_signal_fence(mo) __atomic_signal_fence(mo)
#define atomic_is_lock_free(p) (sizeof(*(p)) <= 8)

#define atomic_load(p) __atomic_load_n((p), memory_order_seq_cst)
#define atomic_load_explicit(p, mo) __atomic_load_n((p), (mo))
#define atomic_store(p, v) __atomic_store_n((p), (v), memory_order_seq_cst)
#define atomic_store_explicit(p, v, mo) __atomic_store_n((p), (v), (mo))
#define atomic_exchange(p, v) __atomic_exchange_n((p), (v), memory_order_seq_cst)
#define atomic_exchange_explicit(p, v, mo) __atomic_exchange_n((p), (v), (mo))

#define atomic_fetch_add(p, v) __atomic_fetch_add((p), (v), memory_order_seq_cst)
#define atomic_fetch_add_explicit(p, v, mo) __atomic_fetch_add((p), (v), (mo))
#define atomic_fetch_sub(p, v) __atomic_fetch_sub((p), (v), memory_order_seq_cst)
#define atomic_fetch_sub_explicit(p, v, mo) __atomic_fetch_sub((p), (v), (mo))
#define atomic_fetch_and(p, v) __atomic_fetch_and((p), (v), memory_order_seq_cst)
#define atomic_fetch_and_explicit(p, v, mo) __atomic_fetch_and((p), (v), (mo))
#define atomic_fetch_or(p, v) __atomic_fetch_or((p), (v), memory_order_seq_cst)
#define atomic_fetch_or_explicit(p, v, mo) __atomic_fetch_or((p), (v), (mo))
#define atomic_fetch_xor(p, v) __atomic_fetch_xor((p), (v), memory_order_seq_cst)
#define atomic_fetch_xor_explicit(p, v, mo) __atomic_fetch_xor((p), (v), (mo))

#define atomic_compare_exchange_strong(p, e, d) __atomic_compare_exchange_n((p), (e), (d), 0, memory_order_seq_cst, memory_order_seq_cst)
#define atomic_compare_exchange_strong_explicit(p, e, d, s, f) __atomic_compare_exchange_n((p), (e), (d), 0, (s), (f))
#define atomic_compare_exchange_weak(p, e, d) __atomic_compare_exchange_n((p), (e), (d), 1, memory_order_seq_cst, memory_order_seq_cst)
#define atomic_compare_exchange_weak_explicit(p, e, d, s, f) __atomic_compare_exchange_n((p), (e), (d), 1, (s), (f))

#define atomic_flag_test_and_set(p) __atomic_exchange_n(&(p)->_val, 1, memory_order_seq_cst)
#define atomic_flag_test_and_set_explicit(p, mo) __atomic_exchange_n(&(p)->_val, 1, (mo))
#define atomic_flag_clear(p) __atomic_store_n(&(p)->_val, 0, memory_order_seq_cst)
#define atomic_flag_clear_explicit(p, mo) __atomic_store_n(&(p)->_val, 0, (mo))

#endif
