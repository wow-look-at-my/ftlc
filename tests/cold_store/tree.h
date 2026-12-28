#pragma once

template <int N>
struct Tree {
	Tree<N - 1> left, right;
	static int leaves() { return 2 * Tree<N - 1>::leaves(); }
	int walk(int seed) const { return left.walk(seed + N) + right.walk(seed - N); }
};
template <>
struct Tree<0> {
	static int leaves() { return 1; }
	int walk(int seed) const { return seed; }
};

struct Bad {
	int code;
};
inline void check(int n) {
	if (n > 100) throw Bad{n};
}
