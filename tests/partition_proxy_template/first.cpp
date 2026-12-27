#include <algorithm>
#include <vector>
#include <iterator>
int first() { std::vector<unsigned> a{1, 2}, b{3}; std::swap(a, b); unsigned x = 1, y = 2; std::swap(x, y); std::iter_swap(a.begin(), b.begin()); return (int)a.size() * 10 + (int)x + (int)a[0]; }
