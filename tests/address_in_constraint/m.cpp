#include <cstdio>

#include "m.h"

int from_a();
int main() {
	Map<char> c;
	c.compact();
	std::printf("%d %d\n", from_a(), c.size());
}
