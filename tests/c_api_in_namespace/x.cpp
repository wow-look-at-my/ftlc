#define MUL 11
namespace lib {
#include "api.h"
}
static int helper(int x) { return x * 1000; }
int x() { lib::z_t z = {4, 0}; return helper(2) + lib::api_inl(&z) + lib::api_run(&z, lib::M_A, [](lib::z_t* q, lib::mode m) { return q->a + m; }); }
