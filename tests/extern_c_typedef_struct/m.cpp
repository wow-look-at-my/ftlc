#include "api.h"
int x();
int main() { z_t z = {3}; return api_run(&z) * 10 + x(); }
