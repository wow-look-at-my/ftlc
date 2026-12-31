#include "arr.h"
template <class T> int total(class Arr<T> const& x, const class Arr<T, Room<8>> volatile* = nullptr) { return int(x.sum()); }
int b() { Arr<int> d; d.v[7] = 9; Arr<long> l; geo::Smooth s; return total(d) + s.run<long, 3>(&l, d) + int(l.sum()); }
