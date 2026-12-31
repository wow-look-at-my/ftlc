#define NUM char
#define SZ 3
#include "t.h"
struct Local { Num a; };
struct Ctor { Num x; Ctor() : x(1) {} int f() { return sizeof(*this); } };
int a(); int b();
int main() { printf("%d %d %d %d ", tsize(1), isize(), (int)sizeof(Local), Ctor().f()); printf("%d ", a()); printf("%d\n", b()); }
