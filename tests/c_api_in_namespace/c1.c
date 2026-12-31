#define MUL 2
#include "api.h"
struct state { int q; };
static int helper(int x) { return x + 1; }
enum { LOCAL = 3 };
typedef short num;
const int api_tab[4] = {1, 2, 3, LOCAL};
int api_run(z_t* z, mode m, cb f) { struct state s = {helper(1)}; z->st = &s; return f(z, m) + z->st->q + sizeof(num) + api_inl(z); }
