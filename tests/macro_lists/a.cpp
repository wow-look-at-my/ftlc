#define FORCEINLINE __attribute__((always_inline)) inline
#define LOCTEXT_LEN 20
#define PI 4
#include "defs.h"
#include "mod.h"
#undef LOCTEXT
#define LOCTEXT "a"
namespace { struct FImpl { char c[5]; FImpl() { ++GCount; } }; FImpl Impl; }
static const char* Table[] = { "zz", "yy", "xx" };
static int Hash(const char* s) { int h = 0; while (*s) h = h * 3 + *s++; return h; }
int A() { return check(1) + Hash(Table[Type_Bar]) + Hash(LOCTEXT) + ModSize() + sizeof(FImpl) * 1000 + PI * 100000 + TArr<int, 7>().num(); }
