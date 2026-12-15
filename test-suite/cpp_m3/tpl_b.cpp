import std;

int helper_a();

int main() {
	std::vector<int> v;
	v.push_back(30);
	v.push_back(5);
	int r = helper_a() + std::min(v[0], v[1]);
	if (r != 17) {
		return 1;
	}
	std::println("multi-tu weak templates ok=", r);
	return 0;
}
