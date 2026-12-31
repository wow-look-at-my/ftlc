#include <stdio.h>
#include "common.h"
int fa(void), fb(void), size_a(void), size_b(void);
static int hook_m(struct Outer *o, int k) { return o->in.k * 1000 + k; }
int main(void) {
	struct Outer o = pack(shared_dev(), 8);
	Dev *d = dev_of(&o);
	printf("%d %d %d %d\n", fa(), fb(), size_a(), size_b());
	printf("%d %d %d\n", d->open(d, 9), the_dev.open(&the_dev, 1), all[1].in.k);
	printf("%d\n", run_all(&o, hook_m));
	return 0;
}
