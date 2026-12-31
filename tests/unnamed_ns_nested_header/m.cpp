#include "h1.h"
extern "C" int printf(const char*, ...);
int a(); int b();
int main() { uf(); printf("%d ", uf()); printf("%d %d\n", a(), b()); }
