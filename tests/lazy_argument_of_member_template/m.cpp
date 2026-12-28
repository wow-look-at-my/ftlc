#include "node.h"
int Eval::run_own(Single& s) const { return get(s, &s.step) + get(s, k, 1); }
int main() { Single s(7); Eval e; int x = e.run(s), y = e.run_own(s); printf("%d %d %d\n", x, y, s.scale); }
