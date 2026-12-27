#define NUM int
#define SZ 4
#include "t.h"
struct Local { Num a; };
struct Ctor { Num x; Ctor() : x(1) {} int f() { return sizeof(*this); } };
int a() { return tsize(2L) + isize() * 1000 + sizeof(Local) * 100000; }
