#include "h.h"
template <class T> static int f(T v) { return v * 2; }
namespace { template <class T> struct Loc { T a; int g() { return 1; } }; }
namespace { struct Helper { int v = 1; Helper(int x) : v(x) {} virtual int run() { return v; } virtual ~Helper() {} }; }
DEFINE_REG(One)
static int table[] = {1, 2, 3};
int a(); int b();
int main() { int x = 4; printf("%d %d %d %d ", f(3), f(&x), Loc<int>().g(), Helper(5).run()); printf("%d %d ", a(), b()); printf("%d %d %d\n", Reg::count(), One_Impl().id(), (int)sizeof(table)); }
