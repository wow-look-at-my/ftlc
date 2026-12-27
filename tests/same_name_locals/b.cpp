#include "h.h"
template <class T> static int f(T v) { return v * 4; }
namespace { template <class T> struct Loc { T a, b; int g() { return 3; } }; }
namespace { struct Helper { long v = 1; int w = 2; Helper(int x) : v(x) {} virtual int run() { return v - w; } virtual ~Helper() {} }; }
namespace { enum Mode { A, B, C }; }
DEFINE_REG(One)
DEFINE_REG(TwoTwo)
static const char* table[] = {"x"};
int b() { int x = 5; return f(3) + f(&x) * 10 + Loc<int>().g() * 100 + Helper(5).run() * 1000 + TwoTwo_Impl().id() * 10000 + sizeof(table) * 100000 + C; }
