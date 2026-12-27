#include "points.h"
#include <cstdio>
int first();
int main() {
	own::Points<unsigned> p{{5, 1, 2, 7, 9, 0, 3, 3, 8, 6, 1, 4}, 2};
	own::Split<unsigned> s{{5}};
	auto m = s.run(p.begin(), p.end());
	unsigned sum = 0, low = 0;
	for (size_t i = 0; i < 6; ++i) sum += p.v[2 * i] * p.v[2 * i + 1], low += (i < m.i) == (p.v[2 * i] < 5);
	printf("%zu %u %u %d\n", m.i, sum, low, first());
}
