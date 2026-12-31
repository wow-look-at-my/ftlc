#include "h.h"
int a();
int b();
struct More : Reg { More() { } int twice() { return name(2); } };
int main() { More x; printf("%d %d %d\n", a(), b(), x.twice()); }
