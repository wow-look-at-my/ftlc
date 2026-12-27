#include "fwd.h"
struct H { static int f(EL::Type t); };
int H::f(EL::Type t) { return int(t); }
int a() { return H::f(EL::Type(4)); }
