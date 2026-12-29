// more.cpp holds Deep.

#include "moves.h"
// This unit has only the declaration of the third one.
namespace Deep { enum class Kind : unsigned char; }
int more() { return int(Move(2).kind) * 100 + int(Kind::Max) + int(IsKnown<Kind>::value); }
