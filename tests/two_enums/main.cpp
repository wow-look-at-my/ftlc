#include "moves.h"
#include <cstdio>
int limits();
int more();
int main() {
	Move a, b(1);
	std::printf("%d %d %d %d %d %d %d\n", limits(), more(), int(a.kind), int(b.kind), a.same(b), count<int>(), value<Kind::Aim>());
}
