#define NUM long
#define SZ 5
#include "t.h"
struct Local { Num a; };
int b() { return tsize(2.0) + isize() * 1000 + sizeof(Local) * 100000; }
