#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {

struct _EcxxBaseEntry {
	const void* base_ti;
	int64_t base_offset;
};

struct _EcxxTypeInfo {
	const void* vptr;
	const char* name;
	int64_t num_bases;
	// Followed by num_bases _EcxxBaseEntry elements at +24
};

static bool ti_equal(const _EcxxTypeInfo* a, const _EcxxTypeInfo* b) {
	if (a == b) {
		return true;
	}
	if (!a || !b || !a->name || !b->name) {
		return false;
	}
	return std::strcmp(a->name, b->name) == 0;
}

static void find_rec(
	const _EcxxTypeInfo* cur_ti,
	uintptr_t cur_addr,
	const _EcxxTypeInfo* dst_ti,
	uintptr_t* found_addr,
	int* match_count
) {
	if (!cur_ti || !dst_ti) {
		return;
	}
	if (ti_equal(cur_ti, dst_ti)) {
		if (*match_count == 0) {
			*found_addr = cur_addr;
			*match_count = 1;
		} else if (*found_addr != cur_addr) {
			*match_count = *match_count + 1;
		}
		return;
	}
	int64_t n = cur_ti->num_bases;
	if (n <= 0) {
		return;
	}
	const _EcxxBaseEntry* bases = reinterpret_cast<const _EcxxBaseEntry*>(
		reinterpret_cast<const uint8_t*>(cur_ti) + 24
	);
	for (int64_t i = 0; i < n; i += 1) {
		const _EcxxTypeInfo* bti = static_cast<const _EcxxTypeInfo*>(bases[i].base_ti);
		uintptr_t baddr = cur_addr + static_cast<uintptr_t>(bases[i].base_offset);
		find_rec(bti, baddr, dst_ti, found_addr, match_count);
		if (*match_count > 1) {
			return;
		}
	}
}

} // namespace

extern "C" void* __ecxx_rtti_find(const void* cur_ti, void* cur_ptr, const void* dst_ti) {
	if (!cur_ti || !cur_ptr || !dst_ti) {
		return nullptr;
	}
	uintptr_t found_addr = 0;
	int match_count = 0;
	find_rec(
		static_cast<const _EcxxTypeInfo*>(cur_ti),
		reinterpret_cast<uintptr_t>(cur_ptr),
		static_cast<const _EcxxTypeInfo*>(dst_ti),
		&found_addr,
		&match_count
	);
	if (match_count != 1) {
		return nullptr;
	}
	return reinterpret_cast<void*>(found_addr);
}

extern "C" void* __ecxx_dynamic_cast(void* ptr, const void* dst_ti) {
	if (!ptr || !dst_ti) {
		return nullptr;
	}
	// vptr sits at *(void**)ptr; Itanium vtable prefix has:
	//   vptr[-2] (offset -16): offset-to-top
	//   vptr[-1] (offset  -8): complete object _ZTI pointer
	const uint8_t* vptr = *reinterpret_cast<const uint8_t* const*>(ptr);
	if (!vptr) {
		return nullptr;
	}
	int64_t off_to_top = *reinterpret_cast<const int64_t*>(vptr - 16);
	const void* dyn_ti = *reinterpret_cast<const void* const*>(vptr - 8);
	uintptr_t comp_addr = reinterpret_cast<uintptr_t>(ptr) + static_cast<uintptr_t>(off_to_top);
	return __ecxx_rtti_find(dyn_ti, reinterpret_cast<void*>(comp_addr), dst_ti);
}
