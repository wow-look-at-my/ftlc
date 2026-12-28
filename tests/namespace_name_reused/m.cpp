#include "meta.h"
extern "C" int printf(const char*, ...);
int a();
int b();
int c();
int main() { printf("%d %d %d %d\n", a(), b(), c(), UI::width(1)); }
