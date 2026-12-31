#include "h.h"
int lex(const Other& o) { return o.v * 1000; }
int a() { int k = 2; return lex(E::A) + lex(E::B) + both(&k); }
