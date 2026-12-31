#define VAL 3
#include "h.h"
extern "C" int printf(const char*, ...);
int a();
int main() { uf(); printf("%d ", uf()); printf("%d %d\n", a(), a()); }
