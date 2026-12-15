export module poly_base;

export int g_poly_dtor = 0;

export struct PolyA {
	int a;
	PolyA(int v) noexcept : a(v) {}
	virtual ~PolyA() { g_poly_dtor += 1; }
	virtual int first() const { return a; }
	virtual int common() const { return a * 2; }
};

export struct PolyB {
	int b;
	PolyB(int v) noexcept : b(v) {}
	virtual ~PolyB() { g_poly_dtor += 10; }
	virtual int second() const { return b; }
	virtual int common() const { return b * 3; }
};

export int dispatch_a(const PolyA* p) {
	return p->first() * 100 + p->common();
}

export int dispatch_b(const PolyB* p) {
	return p->second() * 100 + p->common();
}

export void destroy_b(PolyB* p) {
	delete p;
}
