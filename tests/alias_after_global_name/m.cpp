#define OTHER 1
#include "global.h"
#include "space.h"
#include "cast.h"

#include <cstdio>

int from_a();
struct M {
	template <class T> int operator()(T*) const { return T::size + 1; }
};
int main() { std::printf("%d %d\n", from_a(), Space::Inner::cast(M{})); }
