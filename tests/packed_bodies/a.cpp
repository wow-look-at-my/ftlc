#include "h.h"

static std::string made = twice(std::string("ab"));
int a() {
	static Count kept{early(4)};
	static_assert(mix(9) == mix(9));
	return int(made.size()) + kept.v + twice(3) + int(mix(20));
}
