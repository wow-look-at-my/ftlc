#include "arr.h"
int a(); int b(); int main() { Arr<char> c; c.v[0] = 4; printf("%d %d %d\n", a(), b(), c.sum()); }
