#include "glob.h"
extern "C" int printf(const char*, ...);
int adl();
int main() { topInit(); topInit(); N::init(); printf("%d %d\n", topGet(), adl()); }
