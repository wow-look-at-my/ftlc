// `here` sees one return address for each copy of its caller.
#include <cstdio>
#include <set>

std::set<void *> seen;
int state = 1;
[[gnu::noinline]] int here(int x) {
	seen.insert(__builtin_return_address(0));
	return x + state;
}
int small(int x) { return here(x) ^ 1; }
#define MIDDLE                          \
	state ^= state >> 3;                \
	state += x * 7;                     \
	state ^= state << 2;                \
	return here(x ^ state) ^ 1;
int middle(int x) { MIDDLE }
[[gnu::always_inline]] inline int always(int x) { MIDDLE }

#define TEN(f) f(1) + f(2) + f(3) + f(4) + f(5) + f(6) + f(7) + f(8) + f(9) + f(10)
#define ALL(f) x += TEN(f); x += TEN(f); x += TEN(f); x += TEN(f); x += TEN(f); x += TEN(f); x += TEN(f); x += TEN(f)
template <int N> [[gnu::noinline]] int use_middle(int x) { ALL(middle); return x + N; }
template <int N> [[gnu::noinline]] int use_small(int x) { ALL(small); return x + N; }
[[gnu::noinline]] int use_always(int x) { x += TEN(always); return x; }

int main() {
	int x = use_small<0>(1);
	std::printf("small: %zu copies\n", seen.size());
	seen.clear();
	x += use_middle<0>(x) + use_middle<1>(x) + use_middle<2>(x) + use_middle<3>(x) + use_middle<4>(x) + use_middle<5>(x);
	std::printf("middle: %zu copies\n", seen.size());
	seen.clear();
	x += use_always(x);
	std::printf("always: %zu copies\n", seen.size());
	std::printf("%d\n", x);
}
