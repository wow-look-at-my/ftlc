#pragma once
#include <cstdio>
#include <string>
#include <vector>

// A later unit evaluates this body at compile time after the unit that parsed it packed it.
constexpr long mix(long x) {
	long r = 0;
	for (long i = 0; i < x; ++i) {
		switch (i % 4) {
		case 0: r += i; break;
		case 1: r ^= i << 2; break;
		case 2 ... 3: r = r > 40 ? r - 3 : r + 7;
		}
		if (r > 1000) break;
	}
	return r;
}

struct Count {
	static inline int live = 0;
	int v;
	Count(int n) : v(n) { ++live; }
	~Count() { --live; }
};

template <class T>
T twice(T x) {
	Count c{1};
	auto add = [&](T y) { return T(x + y); };
	return add(x);
}

inline int early(int n) {
	int k = 0;
again:
	Count c{n};
	do { k += c.v; } while (k < 10);
	if (k < 50) goto again;
	return k;
}

inline double wide(double x) { return x * 1.5e300 / 3.25e299 - 0.125; }

int a();
int b();
