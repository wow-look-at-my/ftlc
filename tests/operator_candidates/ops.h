#pragma once
#include <cstdio>
enum class Flag : int { None = 0, One = 1, Two = 2 };
enum Plain { PlainA = 3, PlainB = 4 };
#define FLAG_OPS(E) \
	inline E operator|(E a, E b) { return E(int(a) | int(b)); } \
	inline E& operator|=(E& a, E b) { return a = a | b; }
FLAG_OPS(Flag)
FLAG_OPS(Plain)

struct Name {
	int id;
	explicit Name(long n) : id(int(n)) {}
	Name(const char* s) : id(s[0]) {}
};
struct Path {
	int id;
	Path(const Name& n) : id(n.id + 1000) {}
	Path(Flag f) : id(int(f) + 2000) {}
};
struct Key : Name {
	Key() : Name(7L) {}
};
struct Any {
	int id;
	template <class T> Any(const T& t) : id(int(sizeof t)) {}
};
struct Alias : Path {
	using Path::Path;
};
struct AsName {
	operator Name() const { return Name(9L); }
};
struct Closed {
	int v;
};
inline int operator==(const Closed& a, const Closed& b) { return a.v == b.v; }
inline int operator+(const Name& a, const Name& b) { return a.id + b.id; }
inline int operator-(const Path& a, const Path& b) { return a.id - b.id; }
inline int operator*(const Alias& a, const Closed& b) { return a.id * b.v; }
inline int operator/(const Any& a, const Closed& b) { return a.id * 100 + b.v; }
inline int operator%(const Name& a, const Closed& b) { return a.id * 10 + b.v; }
int operator%(const Path& a, const Closed& b) = delete;

template <class T> int late(T t);
template <class T> int use_late(T t) { return late(t) + 1; }
int from_a();
int from_b();
