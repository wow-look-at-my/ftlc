#include "v.h"
extern "C" int printf(const char*, ...);
int a(); int b(EL::Type); int c(EL::Type);
int main() { printf("%d %d %d\n", a(), b(EL::Fatal), c(EL::No)); }
