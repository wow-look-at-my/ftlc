extern "C" {
#include "lib.h"
}
#include "g.h"
int a() { return lib_a(2) + g::x() + h::x(); }
