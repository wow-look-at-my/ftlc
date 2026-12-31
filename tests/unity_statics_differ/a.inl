#include "s.h"
static int g(double) { return 1; }
static int local(int v) { return v + 2; }
static int through(int (*f)(int)) { return f(3); }
template <class T> static int apply(T t) { return tune(t) + g(1); }
template <class T> static int blend(T t) { return tune(t) - g(1); }
template <class T> static T own = T(1);
namespace { template <class T> int unnamed(T t) { return local(t); } }
namespace {
template <class T> struct Gauge { T n = T(local(1)); int run() const { return int(n) + local(2); } static int count; };
template <class T> int Gauge<T>::count = local(3);
}
int a() {
	printf("%d %d ", Gauge<int>().run(), ++Gauge<int>::count);
	int (*p)(int) = local;
	auto q = &local;
	own<int> += 4, zero<int> += 1, tick(1);
	return printf("a %d %d %d %d %d %d %d %d %d\n", apply(Holder{1}), blend(Holder{1}), through(local), through(&local), p(1), q(1), own<int>, unnamed(1), zero<int> * 10 + tick(1));
}
