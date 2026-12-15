import std;

int helper_a() {
	std::vector<int> v;
	v.push_back(10);
	v.push_back(20);
	return std::min(v[0], v[1]) + static_cast<int>(v.size());
}
