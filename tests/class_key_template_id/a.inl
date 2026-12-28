#include "arr.h"
using namespace geo;
template <class T, int N> int Smooth::run(Arr<T>* out, const Arr<int>& dims) { out->v[N] = T(dims.sum()); return N; }
template int geo::Smooth::run<float, 2>(class Arr<float>*, class Arr<int, struct Room<8> > const&);
template int geo::Smooth::run<long, 3>(class Arr<long>*, class Arr<int, struct Room<8> > const&);
int a() { Arr<int> d; d.v[1] = 5; Arr<float> f; int n = Smooth().run<float, 2>(&f, d); return n * 10 + int(f.sum()); }
