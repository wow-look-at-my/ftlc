#include "api.h"
int api_run(struct z_t* z, enum mode m, cb f) { return f(z, m); }
