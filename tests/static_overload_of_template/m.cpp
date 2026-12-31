#include "h.h"
int a();
int b();
int main() { int x = lex(E::A), y = a(); printf("%d %d %d %d\n", x, y, b(), lex(E::B)); }
