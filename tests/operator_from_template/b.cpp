#include "h.h"
static int same(int& x) { return x; }
void operator<<(Slot& s, long& d) { s.n += d; }
