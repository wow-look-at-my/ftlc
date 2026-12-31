#include "global.h"
#include "space.h"
#include "cast.h"

struct A {
	template <class T> int operator()(T*) const { return T::size; }
};
int from_a() { return Space::Inner::cast(A{}); }
