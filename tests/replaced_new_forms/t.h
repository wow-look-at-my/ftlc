#pragma once
#include <cstddef>
#include <new>
struct Arena { alignas(64) char mem[512]; int used = 0; };
struct Plain { int v = 1; ~Plain() { v = 0; } };
struct alignas(64) Wide { int v = 2; ~Wide() { v = 0; } };
template <class T> int cycle() {
	T* a = new T; T* b = new T[2]; T* c = new (std::nothrow) T;
	int r = a->v + b[1].v + c->v;
	delete a; delete[] b; delete c;
	return r;
}
