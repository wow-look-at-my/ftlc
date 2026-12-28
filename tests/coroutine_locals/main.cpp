#include "co.h"
#include <cstdio>
int main(int argc, char **) {
	auto s = squares(argc, argc + 5);
	while (s.next()) std::printf(" %d", s.value());
	auto w = words({"ab", "longer", "xyz"}, argc + 1);
	while (w.next()) std::printf(" %s", w.value().c_str());
	std::puts(" .");
	Queue q;
	int out[4] = {};
	for (int k = 0; k < 4; ++k) add_up(q, k * 3 + argc, 7 + k, out[k]);
	q.run();
	std::printf("%d %d %d %d\n", out[0], out[1], out[2], out[3]);
}
