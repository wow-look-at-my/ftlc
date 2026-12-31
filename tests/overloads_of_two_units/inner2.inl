#include "lex.h"
int app() { return Lex(No) + Lex(TB<int>{1000}); }
int Lex(EApp e) { return 10 + e; } int Lex(ER::Type t) { return t * 2; }
