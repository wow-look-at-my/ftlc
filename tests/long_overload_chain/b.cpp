#define release own_release
#include "node.h"
#undef release
#include "many.h"
#include <cstdio>
struct Late { int v, w; };
static int rank(const Late &l) { return l.v * l.w; }
void second() {
	Node n{7, {nullptr, 2}};
	K80 k{1};
	Big b;
	b.size = 11;
	std::printf("%d %d %d %d", rank(n), rank(n, 3L), rank(k), rank(k, 2));
	std::printf(" %d %d %d %d\n", rank(b), rank(Late{2, 3}), n.link.own_release, (n < 5) + (b < 12) * 2);
}
