#include <emmintrin.h>
static void __cpuid(int* info, int which) { info[0] = which; }
int leaf();
int main() { int i[4]; __cpuid(i, 7); return i[0] == 7 && leaf() ? 0 : 1; }
