#include "h.h"
int a();
namespace { struct Dep { int v; }; void operator<<(Slot& s, Dep& d) { s.n += d.v; } Ar& operator<<(Ar& s, Dep& d) { s.k += d.v; return s; } }
int main() { Slot s; Arr<Dep> x{{{1}, {2}}}; s << x; Ar r; r << x; printf("%d %d %d\n", s.n, r.k, a()); }
