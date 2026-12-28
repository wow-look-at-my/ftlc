#define MORE 30
#include "meta.h"
class Own {};
int info(const Own*) { return 7; }
#include "decl.h"
int info(const Late*) { return 100; }
int b() { return Use::late() + Meta<Own>::get() + more(); }
