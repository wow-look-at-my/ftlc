#include "api.h"
int api_run(z_t* z, mode m, cb f) { return f(z, m); }
