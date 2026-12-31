#include "t.h"
inline void* operator new(std::size_t n, Arena& a) { void* p = a.mem + a.used; a.used += int(n); return p; }
inline void* operator new[](std::size_t n, Arena& a) { void* p = a.mem + a.used; a.used += int(n); return p; }
inline void operator delete(void*, Arena& a) { a.used = -1; }
int a() {
	static Arena ar;
	Wide* w = new (ar) Wide; Plain* p = new (ar) Plain[3];
	Plain* q = new Plain; Wide* r = new Wide[2];
	int s = w->v + p[2].v + q->v + r[1].v + ar.used;
	delete q; delete[] r;
	return s + cycle<Plain>() + cycle<Wide>();
}
