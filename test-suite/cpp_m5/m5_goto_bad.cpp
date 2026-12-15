struct NonTrivial {
	int x;
	NonTrivial(int v) : x(v) {}
	~NonTrivial() { x = 0; }
};

int main() {
	goto skip;
	NonTrivial nt(42);
skip:
	return 0;
}
