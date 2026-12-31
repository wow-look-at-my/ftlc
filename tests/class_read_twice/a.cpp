#include "tok.h"
struct Extra { int k; };
namespace p { int sum(const List& l, Extra* e) { return l.first.v + e->k; } Opt<Tok> make(int v) { return Tok(v * 2); } }
int a() { Extra x{5}; return p::sum(p::List(3), &x); }
