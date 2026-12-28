#define MORE 7
#include "h.h"
int b() { return lex(E::B) + more() + lex(Other{3}); }
