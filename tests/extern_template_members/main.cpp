#include "attr.h"
#include <cstdio>
int main() {
	Attr<X> a(X{7});
	a.value().n++;
	const Base& b = a;
	Attr<Y> c(Y{5});
	const Base* d = &c;
	Attr<X>::In in{{1}};
	printf("%d %d %d %d %d\n", a.write(), b.write(), c.value().n, d->write(), in.twice());
}
