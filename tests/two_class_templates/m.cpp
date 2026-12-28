#include <cstdio>

#include "second.h"

int from_a();
int from_b();
int main() {
	Ring<unsigned> r(4);
	std::printf("%d %d %d\n", from_a(), from_b(), r.count);
}
