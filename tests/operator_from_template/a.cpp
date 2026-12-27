#include "h.h"
namespace { struct Dep { int v; }; void operator<<(Slot& s, Dep& d) { s.n += d.v * 10; } Ar& operator<<(Ar& s, Dep& d) { s.k += d.v * 100; return s; } }
int a() { Slot s; Arr<Dep> x{{{1}, {2}}}; s << x; Arr<int> y{{5, 6}}; s << y; Ar r; r << x; return s.n + r.k; }
