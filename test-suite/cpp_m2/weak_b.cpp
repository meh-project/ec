inline int shared_mul(int a, int b) {
	return a * b;
}

int from_a(int x);

int main() {
	int r = from_a(7) + shared_mul(3, 7);
	return r == 42 ? 0 : 1;
}
