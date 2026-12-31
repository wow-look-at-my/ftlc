#include "s.h"
int gv = 5;
int late = 6;
namespace core { int level = 7; extern const int fixed = 8; int arr[4] = {1, 2, 3, 4}; thread_local int tl = 9; int over(long) { return 1; } }
int Cnt::made = 10;
int twice(int v) { return v * 2; }
extern "C" { int cvar = 11; int cfn(int v) { return v + 11; } }
int over(int) { return 100; }
int a() { gv++, core::level++, core::arr[3]++, core::tl++, Cnt::made++, cvar++, shared_inline++, hdr_static++; return gv + late + core::level + core::fixed + hdr_static; }
