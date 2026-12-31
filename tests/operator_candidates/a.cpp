#include "ops.h"

struct OnlyA {
	int v;
};
inline int operator==(const OnlyA& a, const OnlyA& b) { return a.v + b.v; }
inline int operator+(const OnlyA& a, int b) { return a.v * b; }

int from_a() {
	Flag f = Flag::One;
	f |= Flag::Two;
	Plain p = PlainA;
	p |= PlainB;
	Key k;
	Closed c{5};
	int n = std::printf("%d %d %d\n", int(f), int(p), PlainA | 8);
	n += std::printf("%d %d %d\n", k + "a", "b" + k, AsName() + k);
	n += std::printf("%d %d\n", Path(k) - k, Path(k) - Flag::Two);
	n += std::printf("%d %d %d\n", k * c, 'x' / c, k % c);
	n += std::printf("%d %d %d\n", c == Closed{5}, OnlyA{3} == OnlyA{4}, OnlyA{3} + 4);
	return n + use_late(2);
}
