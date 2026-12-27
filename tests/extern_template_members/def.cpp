#include "attr.h"
static int put(const X& x) { return x.n + 100; }
template struct Attr<X>;
template <> int Attr<Y>::write() const { return _value.n + 1000; }
static int put(const Y& y) { return y.n; }
template struct Attr<Y>;
