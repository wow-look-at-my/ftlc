#include "common.h"
struct Priv { int fd; };
enum { SIZE = 3 };
typedef short unit_t;
struct Table { unit_t t[SIZE]; };
static struct Priv p = {1};
static int open_a(Dev *d, int k) { return d->hidden->fd * 10 + k; }
Dev the_dev = {5, &p, open_a};
struct Outer all[2] = {{&the_dev, {&the_dev, 1}}, {&the_dev, {&the_dev, 2}}};
static int hook_a(struct Outer *o, int k) { return o->dev->hidden->fd + o->in.k + k; }
extern int hook_b(struct Outer *o, int k);
Hook hooks[2] = {hook_a, hook_b};
Dev *dev_of(struct Outer *o) { return o->in.back; }
int size_a(void) { return sizeof(struct Table); }
int fa(void) { return dev_of(&all[1])->hidden->fd + the_dev.open(&the_dev, 2); }
