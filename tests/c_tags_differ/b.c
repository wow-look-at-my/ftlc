#include "common.h"
struct Priv { double io; char name[4]; };
enum { SIZE = 5 };
typedef long unit_t;
struct Table { unit_t t[SIZE]; };
static struct Priv p = {2, "x"};
static int open_b(Dev *d, int k) { return (int)d->hidden->io * 100 + k + d->hidden->name[0]; }
static Dev own = {6, &p, open_b};
Dev *shared_dev(void) { return &own; }
struct Outer pack(Dev *d, int k) {
	struct Outer o = {d, {d, k}};
	return o;
}
int hook_b(struct Outer *o, int k) { return o->dev->n * k; }
int size_b(void) { return sizeof(struct Table); }
int run_all(struct Outer *o, Hook h) { return h(o, 7) + hooks[0](&all[0], 1) + hooks[1](&all[1], 2); }
int fb(void) {
	struct Outer o = pack(&own, 4);
	struct Inner in = o.in;
	return (int)dev_of(&o)->hidden->io + in.k + (int)shared_dev()->hidden->io + own.open(&own, 3) + the_dev.n;
}
