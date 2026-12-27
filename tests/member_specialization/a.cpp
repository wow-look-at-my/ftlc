#define MODE 2
#include "h.h"
int a() { FM4f m{2.5f}; FM4d d{3.0}; return int(m.ToQuat().v + d.ToQuat().v) + per_unit * 100; }
