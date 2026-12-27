namespace lib {
#include "api.h"
}
int x() { lib::z_t z = {4}; return lib::api_run(&z, lib::M_B, [](lib::z_t* q, lib::mode m) { return q->a + m; }); }
