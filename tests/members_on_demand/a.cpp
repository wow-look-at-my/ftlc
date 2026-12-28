#include "h.h"

int a() {
	Box<Num> x(Num(4));
	static_assert(Same<Box<Num>::Probed, long>::value);
	static_assert(HasGone<Box<Num>> && !HasSecret<Box<Num>> && !HasNone<Box<Num>>);
	Square<int> s;
	const Shape<int>& r = s;
	return int(x.get()) * 100 + x.open() + r.twice();
}
