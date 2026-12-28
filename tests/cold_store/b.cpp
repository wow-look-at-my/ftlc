#include "tree.h"

#include <functional>
#include <string>

int count_b(int n) {
	std::function<int(int)> f = [n](int k) { return k <= 1 ? n : k * n; };
	std::string s;
	for (int k = 0; k < n; ++k) s += std::to_string(f(k));
	return int(s.size()) + Tree<3>{}.walk(n);
}
