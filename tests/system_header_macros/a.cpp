// The macro __cpuid of <cpuid.h> must not reach the other file.
#include <cpuid.h>
int leaf() { unsigned a, b, c, d; __cpuid(0, a, b, c, d); return a != 0; }
