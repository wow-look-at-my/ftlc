#include "tok.h"
#include "extra.h"
int c() { p::Extra x{7}; x.more = &x; p::Tok t(9); t.next = &t; return x.more->n * 10 + p::make(t.next->v).t.v; }
