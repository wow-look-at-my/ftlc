#include "tree.h"

#include <algorithm>
#include <vector>

int count_a(int n) {
	Tree<8> t;
	std::vector<int> v;
	for (int k = 0; k < n; ++k) v.push_back(t.walk(k));
	std::sort(v.begin(), v.end());
	return v.back();
}
