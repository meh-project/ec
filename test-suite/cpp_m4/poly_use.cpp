import poly_base;

struct PolyDerived : public PolyA, public PolyB {
	int c;
	PolyDerived(int x, int y, int z) noexcept : PolyA(x), PolyB(y), c(z) {}
	~PolyDerived() override { g_poly_dtor += 100; }
	int first() const override { return a + c; }
	int second() const override { return b + c; }
	int common() const override { return a + b + c; }
};

int main() {
	PolyDerived d(2, 3, 5);
	// first() = 7, common() = 10 -> 710
	if (dispatch_a(&d) != 710) { return 1; }
	// second() = 8, common() = 10 -> 810 (via secondary vtable + this-adjustment thunks!)
	if (dispatch_b(&d) != 810) { return 2; }

	// Cross-module secondary-base virtual delete (destructor + free(complete_obj) inside poly_base.o)
	PolyB* bp = new PolyDerived(1, 4, 6);
	if (dispatch_b(bp) != 1011) { return 3; }
	destroy_b(bp);
	// ~PolyDerived (+100), ~PolyB (+10), ~PolyA (+1) = 111
	if (g_poly_dtor != 111) { return 4; }
	return 0;
}
