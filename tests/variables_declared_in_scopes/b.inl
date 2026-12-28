#include "s.h"
int over(double) { return 200; }
namespace core { int over(double) { return 300; } }
template <class T> int block(T v) { extern int gv; extern int twice(int); return gv + twice(v); }
namespace core {
extern int level;
extern const int fixed;
extern int arr[];
extern thread_local int tl;
int read() { return level * 1000 + fixed * 100 + arr[3] * 10 + tl; }
}
extern "C" { extern int cvar; int cfn(int); }
using core::level;
int b() {
	extern int late;
	int& r = core::level;
	r += 1;
	return printf("%d %d %d %d %d %d %d %d %d %d\n", block(4), late, core::read(), level, Cnt::made, cvar, cfn(1), over(1), core::over(1L), shared_inline * 10 + hdr_static);
}
