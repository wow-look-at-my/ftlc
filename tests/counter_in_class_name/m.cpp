int before[__COUNTER__ + 1];
#include "h.h"
int a();
int main() { Owner o; int r = a(); printf("%d %d %d\n", r, use(o), Owner::total); }
