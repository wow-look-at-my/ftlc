#include <cstdio>

#include "h.h"

int main() {
	Tree<int, Volume<char>, double, 3> a;
	Tree<int, Volume<short>, double, 3> b;
	Vec3<double, double, 3> v{};
	std::vector<double> q;
	std::printf("%d %d %d %d %d\n", a.find(0, v)[0], b.find(0, v)[0], a.find(0, q)[0], b.find(0, q)[0], a.size());
}
