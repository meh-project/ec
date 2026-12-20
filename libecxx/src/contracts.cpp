#include <contracts>

extern "C" {
	struct __ecxx_FILE;
	int fprintf(__ecxx_FILE* stream, const char* fmt, ...);
	void abort();
#if defined(__APPLE__)
	extern __ecxx_FILE* __stderrp;
#define __ECXX_STDERR __stderrp
#else
	extern __ecxx_FILE* stderr;
#define __ECXX_STDERR stderr
#endif
}

static __ecxx_contract_handler_fn g_ecxx_contract_handler = nullptr;

extern "C" void __ecxx_set_contract_handler(__ecxx_contract_handler_fn fn) {
	g_ecxx_contract_handler = fn;
}

extern "C" void __ecxx_contract_violation(const char* file, long line, const char* kind, const char* comment, int enforce) {
	__ecxx_contract_handler_fn h = g_ecxx_contract_handler;
	if (h != nullptr) {
		h(file, line, kind, comment);
	} else {
		fprintf(__ECXX_STDERR, "contract violation (%s) at %s:%ld: %s\n",
			kind ? kind : "contract",
			file ? file : "<unknown>",
			line,
			comment ? comment : "");
	}
	if (enforce != 0) {
		abort();
	}
}
