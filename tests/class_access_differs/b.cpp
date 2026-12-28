#define OWNER
#include "h.h"
Reg::Reg() {}
Reg::~Reg() {}
Reg& Reg::get() { static Reg r; return r; }
int Reg::name(int k) const {
	const IntPri* p = const_cast<Reg*>(this)->m.find();
	return p->n * k;
}
int b() { Reg own; return 100 * __is_constructible(Reg) + own.name(3) + inl(); }
