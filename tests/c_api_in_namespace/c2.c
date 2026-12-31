#define MUL 3
#include "api.h"
struct state { long q, r; };
static long helper(long x) { return x + 2; }
enum { LOCAL = 4 };
typedef long num;
int c2(void) { struct state s = {1, helper(2)}; z_t z = {5, 0}; return s.r + sizeof(num) + sizeof(s) + LOCAL + api_inl(&z); }
