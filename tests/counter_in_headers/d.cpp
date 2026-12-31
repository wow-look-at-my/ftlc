#include "names.h"
OWN_TYPE(__COUNTER__, 13)
int d() { return printf("%d %d %d\n", own_item(), in_names(), __COUNTER__); }
