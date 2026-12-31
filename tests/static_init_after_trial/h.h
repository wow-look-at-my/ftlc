#pragma once
#include <cstdio>
struct Data { const char *n; void (*attr)(int &); };
inline int registered = 0;
struct Reg { Reg(const Data &d) { int k = 1; if (d.attr) d.attr(k); registered += k; } };
template <class T> class Spin {
	static const Data &own() { static Data d{"Spin", &Spin::attr}; return d; }
	static void attr(int &);
public:
	static const Data &data() { return own(); }
	// The first unit makes the class while it tries to read an expression.
	static inline Reg reg = Spin::data();
	T value{};
};
