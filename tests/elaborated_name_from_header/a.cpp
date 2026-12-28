#include "fwd.h"
#include "base.h"

class Late {
public:
	int n = 7;
};
Ref<Late> Base::make() { return {new Late}; }
int number(Base& b) { return b.make().p->n; }
