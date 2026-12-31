#include "h.h"
template <class T> static int f(T v) { return v * 3; }
namespace { template <class T> struct Loc { T a, b; int g() { return 2; } }; }
namespace { struct Helper { long v = 1; int w = 2; Helper(int x) : v(x) {} virtual int run() { return v + w; } virtual ~Helper() {} }; }
DEFINE_REG(One)
static int table[] = {1, 2, 3, 4};
int a() { int x = 5; return f(3) + f(&x) * 10 + Loc<int>().g() * 100 + Helper(5).run() * 1000 + One_Impl().id() * 10000 + sizeof(table) * 100000; }
