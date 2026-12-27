extern "C" int printf(const char*, ...);
extern "C" {
#include "lib.h"
}
int a();
int main() { printf("%d %d\n", lib_a(1) + lib_v, a()); }
