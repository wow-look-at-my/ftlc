#include "meta.h"
#include "decl.h"
class Early { int k; };
int info(const Early* p) { return int(sizeof(*p)); }
int a() { return Use::early(); }
