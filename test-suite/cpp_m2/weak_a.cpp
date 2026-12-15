inline int shared_mul(int a, int b) {
	return a * b;
}

int from_a(int x) {
	return shared_mul(x, 3);
}
