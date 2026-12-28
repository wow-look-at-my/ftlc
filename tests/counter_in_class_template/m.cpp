constexpr int used = __COUNTER__;
#include "h.h"

#include <cstdio>

int main() {
	User u;
	std::printf("%d %d %d\n", size_in_a(u), u.h.size(), used);
}
