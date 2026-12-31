#include "node.h"
int Eval::run(Single& s) const { return get(s, &k) + get(s, k, 2); }
