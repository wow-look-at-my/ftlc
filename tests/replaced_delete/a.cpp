#include "own.h"
void a() {
	Own<int> i(new int(3));
	Own<Base> n(new Named);
	OwnMany<long> m(5);
	Own<Wide> w(make<Wide>());
	OwnMany<Wide> v(3);
}
