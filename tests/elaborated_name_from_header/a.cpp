#include "fwd.h"
#include "base.h"
#include "late.h"

Ref<Late> Base::make() { return {new Late}; }
int number(Base& b) { return b.make().p->n; }
