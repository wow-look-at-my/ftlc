#include "many.h"
#include <cstdio>
struct Late { int v; };
static int rank(const Late &l) { return l.v + 1000; }
void first() {
	Node n{4, {nullptr, 1}};
	K17 k{5};
	Child c;
	c.v = 6;
	std::printf("%d %d %d %d", rank(n), rank(n, 3L), rank(k), rank(k, 2));
	std::printf(" %d %d %d %d", rank(c), rank(Mode::on), rank(three), rank(2.5));
	std::printf(" %d %d %d %d", rank("a"), rank(Tag<9>{1}), rank(Late{2}), n.link.release);
	std::printf(" %d%d%d%d\n", n < 5, k < 5, k == K17{5}, c < 9);
}
