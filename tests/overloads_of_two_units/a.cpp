#include "lex.h"
namespace { struct Q {}; int Lex(Q) { return 7; } }
int other() { return Lex(Q()) + Lex(Yes); }
