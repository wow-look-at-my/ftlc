#include "ops.h"

struct OnlyB {
	int v;
	OnlyB(const Closed& c) : v(c.v * 2) {}
};
inline int operator==(const OnlyB& a, const OnlyB& b) { return a.v - b.v; }
template <class T> int late(T t) { return int(t) * 11; }
template int late<int>(int);

int from_b() {
	Closed c{6};
	OnlyB b(c);
	Key k;
	int n = std::printf("%d %d %d\n", b == Closed{1}, c == c, Flag::One == Flag::Two);
	return n + (k % c) + int(Flag::One | Flag::Two);
}
