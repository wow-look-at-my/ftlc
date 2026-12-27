#define VAL 11
#include "h.h"
namespace oo { namespace { int mine = 70; int own() { return ++mine; } struct L { int a, b; }; } }
int a() { return P().g() + oo::hf() + oo::own() + sizeof(oo::L); }
