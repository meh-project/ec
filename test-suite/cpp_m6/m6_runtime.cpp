#include <typeinfo>
#include <stdexcept>
#include <memory>
#include <chrono>
#include <string>
#include <cstring>
#include <cstdio>

static int dtor_trace = 0;

struct ScopeGuard {
    int id;
    ScopeGuard(int i) : id(i) {}
    ~ScopeGuard() { dtor_trace = dtor_trace * 10 + id; }
};

struct BaseA {
    int a = 11;
    virtual ~BaseA() {}
    virtual int tag() const { return 1; }
};

struct BaseB {
    int b = 22;
    virtual ~BaseB() {}
    virtual int tagB() const { return 2; }
};

struct DerivedAB : BaseA, BaseB {
    int c = 33;
    int tag() const override { return 10; }
    int tagB() const override { return 20; }
};

struct UnrelatedPoly {
    int u = 99;
    virtual ~UnrelatedPoly() {}
};

// Wave 1: conversion operator `operator T()`
struct Meter {
    int value;
    Meter(int v) : value(v) {}
    operator int() const { return value; }
};

// Wave 1: SFINAE with enable_if / void_t
template <typename T>
struct HasValueType {
    static constexpr bool value = false;
};

template <typename T>
typename std::enable_if<sizeof(T) == 4, int>::type classify_size(T) {
    return 32;
}

template <typename T>
typename std::enable_if<sizeof(T) == 8, int>::type classify_size(T) {
    return 64;
}

void level2_throw(int mode) {
    ScopeGuard g2(2);
    if (mode == 1) throw 123;
    if (mode == 2) throw DerivedAB();
    if (mode == 3) throw std::runtime_error("boom");
}

void level1_call(int mode) {
    ScopeGuard g1(1);
    level2_throw(mode);
}

int main() {
    // 1. RTTI: static & polymorphic typeid, dynamic_cast (downcast, crosscast, void*, ref)
    if (typeid(int) != typeid(int)) return 1;
    if (typeid(int) == typeid(double)) return 2;
    if (std::strcmp(typeid(int).name(), "i") != 0) return 3;

    DerivedAB dab;
    BaseA* ba = &dab;
    BaseB* bb = &dab;
    if (typeid(*ba) != typeid(DerivedAB)) return 4;
    if (typeid(*bb) != typeid(DerivedAB)) return 5;
    if (typeid(*ba) == typeid(BaseA)) return 6;

    DerivedAB* d1 = dynamic_cast<DerivedAB*>(ba);
    DerivedAB* d2 = dynamic_cast<DerivedAB*>(bb);
    if (!d1 || !d2 || d1 != d2 || d2->c != 33) return 7;

    BaseB* cross_b = dynamic_cast<BaseB*>(ba);
    BaseA* cross_a = dynamic_cast<BaseA*>(bb);
    if (!cross_b || cross_b->b != 22 || cross_b->tagB() != 20) return 8;
    if (!cross_a || cross_a->a != 11 || cross_a->tag() != 10) return 9;

    if (dynamic_cast<void*>(bb) != (void*)&dab) return 10;
    BaseA plain_a;
    if (dynamic_cast<DerivedAB*>(&plain_a) != nullptr) return 11;
    if (dynamic_cast<UnrelatedPoly*>(ba) != nullptr) return 12;

    // 2. Exceptions: cross-frame int + RAII unwinding
    dtor_trace = 0;
    int got = 0;
    try {
        ScopeGuard g0(9);
        level1_call(1);
        return 13;
    } catch (int v) {
        got = v;
    }
    if (got != 123 || dtor_trace != 219) return 14;

    // 3. Exceptions: derived caught by secondary base ref (MI adjustment)
    dtor_trace = 0;
    int got_b = 0;
    try {
        ScopeGuard g0(9);
        level1_call(2);
        return 15;
    } catch (const BaseB& rb) {
        got_b = rb.b;
    }
    if (got_b != 22 || dtor_trace != 219) return 16;

    // 4. Exceptions: nested try + catch(...) + rethrow
    dtor_trace = 0;
    int rethrown_ok = 0;
    try {
        ScopeGuard g4(4);
        try {
            ScopeGuard g5(5);
            throw 77;
        } catch (...) {
            throw;
        }
    } catch (int v) {
        rethrown_ok = (v == 77);
    }
    if (!rethrown_ok || dtor_trace != 54) return 17;

    // 5. Exceptions: dynamic_cast<Ref&> throws std::bad_cast (deriving from std::exception with live vptr)
    int bad_cast_ok = 0;
    try {
        DerivedAB& bad = dynamic_cast<DerivedAB&>(plain_a);
        (void)bad;
        return 18;
    } catch (const std::exception& e) {
        if (std::strcmp(e.what(), "std::bad_cast") == 0) {
            bad_cast_ok = 1;
        }
    }
    if (!bad_cast_ok) return 19;

    // 5b. typeid(*nullptr) throws std::bad_typeid (deriving from std::exception)
    int bad_typeid_ok = 0;
    try {
        BaseA* null_a = nullptr;
        const std::type_info& ti_null = typeid(*null_a);
        (void)ti_null;
        return 25;
    } catch (const std::exception& e) {
        if (std::strcmp(e.what(), "std::bad_typeid") == 0) {
            bad_typeid_ok = 1;
        }
    }
    if (!bad_typeid_ok) return 26;

    // 5c. Nested catch inside active catch + outer throw; (exception stack)
    int nested_rethrow_ok = 0;
    try {
        try {
            throw 303;
        } catch (int outer_v) {
            int inner_v = 0;
            try {
                throw 404;
            } catch (int iv) {
                inner_v = iv;
            }
            if (outer_v == 303 && inner_v == 404) {
                throw;
            }
        }
    } catch (int rethrown_v) {
        nested_rethrow_ok = (rethrown_v == 303);
    }
    if (!nested_rethrow_ok) return 27;

    // 5d. Sibling blocks at same scope depth with different RAII slots (ehSnapKey)
    dtor_trace = 0;
    try {
        {
            ScopeGuard g_first(7);
            (void)g_first;
        }
        {
            ScopeGuard g_second(8);
            throw 55;
        }
    } catch (int v) {
        if (v != 55) return 28;
    }
    if (dtor_trace != 78) return 29;

    // 6. Wave 1: operator T(), local class, SFINAE, shared_ptr, chrono
    Meter m(42);
    int mv = m;
    if (mv != 42) return 20;

    struct LocalAdder {
        int base;
        int add(int x) const { return base + x; }
    };
    LocalAdder la;
    la.base = 10;
    if (la.add(5) != 15) return 21;

    int i32 = 1;
    long long i64 = 2;
    if (classify_size(i32) != 32 || classify_size(i64) != 64) return 22;

    auto sp = std::make_shared<int>(99);
    auto sp2 = sp;
    if (!sp || *sp != 99 || sp.use_count() != 2) return 23;

    auto t0 = std::chrono::steady_clock::now();
    auto t1 = std::chrono::steady_clock::now();
    if ((t1 - t0).count() < 0) return 24;

    std::printf("ecp M6 runtime ok=true trace=%d sp=%d\n", dtor_trace, *sp2);
    return 0;
}
