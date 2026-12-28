#include "own.h"
#include <cstdio>
extern int live, wrong;
void a();
int main() {
	a();
	{
		Own<short> i(new short(3));
		Own<Named> n(new Named);
		OwnMany<char> m(5);
		Own<Wide> w(make<Wide>());
		Own<Wide> x(new Wide);
		std::printf("%d\n", live);
	}
	std::printf("%d %d\n", live, wrong);
}
