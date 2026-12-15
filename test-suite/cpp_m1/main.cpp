import std;
import counter;

int add_by_ref(int& acc, const int& delta) {
	acc += delta;
	return acc;
}

int test_early_return(bool early) {
	Counter outer(100, kDefaultStart);
	outer.inc();
	outer.inc(Mode::Double);
	if (early) {
		Counter inner(101, 5);
		inner.inc(3);
		return outer.value() + inner.value();
	}
	return outer.value();
}

int main() {
	std::println("ecp M1 start");

	// Nested scope RAII + reverse destruction order
	{
		Counter a(1, 0);
		Counter b(2, 5);
		a.inc();
		b.inc(Mode::Double);
		std::println("a=", a.value());
		std::println("b=", b.value());
	}

	// Loop RAII with continue and break
	for (int i = 0; i < 4; i++) {
		Counter loop_c(10 + i, i);
		if (i == 0) {
			continue;
		}
		if (i == 2) {
			break;
		}
	}

	// Early return RAII unwind
	int r = test_early_return(true);
	std::println("early=", r);

	// Reference binding (T& and const T& temporary materialisation)
	int acc = 20;
	int total = add_by_ref(acc, 22);
	std::println("ref=", total);

	// Heap allocation via std module
	void* mem = std::alloc_bytes(64);
	if (mem == nullptr) {
		return 2;
	}
	std::free_bytes(mem);

	std::println("live=", live_counters());
	std::println("dtors=", dtor_calls());

	if (r != 21) { return 3; }
	if (total != 42) { return 4; }
	if (live_counters() != 0) { return 5; }
	if (dtor_calls() != 7) { return 6; }

	std::println("ecp M1 pass");
	return 0;
}
