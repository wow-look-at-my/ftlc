#include "v.h"
#include "fwd.h"
enum class EM : int { X = 7 };
int c(EL::Type t) { return t + int(EM::X); }
