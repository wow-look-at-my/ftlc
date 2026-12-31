#define MODE 1
#include "h.h"
int a();
int main() { FM4f m{2.0f}; FM4d d{3.0}; printf("%d %d %d %d\n", (int)m.ToQuat().v, (int)d.ToQuat().v, a(), per_unit); }
