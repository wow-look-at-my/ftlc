#include "shared.h"
int a();
int b();
namespace core { int outer_names(); }
namespace core { int limit = 9; int describe(const Vec& v) { return v.x * v.y; } }
int main() { int x = a(), y = b(); printf("%d %d %d %d %d\n", x, y, core::outer_names(), core::limit, core::Printer<core::Vec>()({3, 5})); }
