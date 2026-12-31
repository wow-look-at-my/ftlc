#pragma once
#include "node.h"
// So many overloads that a call looks only at those that can take its first arguments.
template <int N> struct Tag { int v; };
#define ONE(n) \
	struct K##n { int v; friend bool operator==(const K##n &a, const K##n &b) { return a.v == b.v; } }; \
	inline int rank(const K##n &k) { return n * 100 + k.v; } \
	inline int rank(const K##n &k, int by) { return rank(k) * by; } \
	inline bool operator<(const K##n &a, int b) { return a.v < b; }
#define TEN(n) ONE(n##0) ONE(n##1) ONE(n##2) ONE(n##3) ONE(n##4) ONE(n##5) ONE(n##6) ONE(n##7) ONE(n##8) ONE(n##9)
TEN(1) TEN(2) TEN(3) TEN(4) TEN(5) TEN(6) TEN(7) TEN(8)
struct FromInt { int v; FromInt(int x) : v(x + 1) {} };
struct Child : K42 { };
enum class Mode { off, on };
enum Plain { zero, three = 3 };
inline int rank(FromInt f) { return -f.v; }
inline int rank(Mode m) { return m == Mode::on ? 7 : 8; }
inline int rank(double d) { return int(d * 4); }
inline int rank(const char *s) { return s[0]; }
template <int N> int rank(const Tag<N> &t) { return N + t.v; }
// Units see Node in multiple ways. The text of this header names that of its first unit.
inline int rank(const Node &n) { return n.size * 2; }
inline int rank(const Node &n, long by) { return n.size * int(by); }
inline bool operator<(const Node &n, int b) { return n.size < b; }
struct Big : Node { int more = 2; };
