#ifndef COMMON_H
#define COMMON_H
typedef struct Dev Dev;
struct Priv;
struct Dev { int n; struct Priv *hidden; int (*open)(Dev *, int); };
struct Outer { Dev *dev; struct Inner { Dev *back; int k; } in; };
typedef int (*Hook)(struct Outer *, int);
Dev *dev_of(struct Outer *o);
Dev *shared_dev(void);
struct Outer pack(Dev *d, int k);
extern Dev the_dev;
extern struct Outer all[2];
extern Hook hooks[2];
int run_all(struct Outer *o, Hook h);
#endif
