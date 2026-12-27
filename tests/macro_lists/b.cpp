#define BUILD_CHECK 0
#include "defs.h"
#include "core.h"
#define FORCEINLINE
#define LOCTEXT_LEN 200
#include "mod.h"
struct FBar : FMod { FBar() : FMod{FName(9), 3u} {} };
namespace { struct FImpl { char c[9]; FImpl() { GCount += 10; } }; FImpl Impl; }
static long Hash(const char* s) { return *s; }
int B() { return check(0) + Hash("q") + ModSize() + sizeof(FImpl) * 1000 + FBar().Get() + Add(3); }
