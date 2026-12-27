#include "extra.h"
#include "tok.h"
namespace p { int sum(const List& l, Extra* e) { return l.first.v * e->n; } }
int b() { p::Extra x{50}; return p::sum(p::List(3), &x) + p::make(4).t.v; }
