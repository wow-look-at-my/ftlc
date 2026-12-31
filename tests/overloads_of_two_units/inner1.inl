#include "lex.h"
enum Phase { P0, P1 };
namespace { int Lex(Phase p) { return 100 + p; } }
int phase() { return Lex(P1) + Lex(ER::Bad); }
