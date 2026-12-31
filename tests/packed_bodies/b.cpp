#include "h.h"

constexpr long at_compile_time = mix(20);
static int cells[mix(5)];
int b() {
	std::vector<int> v{1, 2, early(7)};
	int sum = 0;
	for (int x : v) sum += twice(x);
	return sum + int(at_compile_time) + int(sizeof cells / sizeof *cells);
}
