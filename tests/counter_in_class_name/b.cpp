#define MORE __COUNTER__ + __COUNTER__
#include "h.h"
int use(const Owner& o) { return o.get() * 100 + more(); }
