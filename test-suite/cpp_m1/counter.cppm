export module counter;

import std;

export enum class Mode : int {
	Normal = 1,
	Double = 2
};

export constexpr int kDefaultStart = 10;

int g_live_counters = 0;
int g_dtor_calls = 0;

export int live_counters() {
	return g_live_counters;
}

export int dtor_calls() {
	return g_dtor_calls;
}

export class Counter {
	int id_;
	int val_;

public:
	Counter(int id, int start = 0) : id_(id), val_(start) {
		g_live_counters++;
		std::println("ctor:", id_);
	}

	~Counter() {
		g_live_counters--;
		g_dtor_calls++;
		std::println("dtor:", id_);
	}

	void inc(int delta = 1) {
		val_ += delta;
	}

	void inc(Mode m) {
		switch (m) {
		case Mode::Normal:
			val_ += 1;
			break;
		case Mode::Double:
			val_ += 2;
			break;
		default:
			break;
		}
	}

	int value() const {
		return val_;
	}

	int id() const {
		return id_;
	}
};

static_assert(sizeof(Counter) == 8, "Counter must be 8 bytes");
static_assert(alignof(Counter) == 4, "Counter alignment must be 4");
