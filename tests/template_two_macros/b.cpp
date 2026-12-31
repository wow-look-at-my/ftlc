#define EXTRA 0
#define MORE 6
#include "vec.h"
int fb() { return VecS(5, MORE_VALUE).sum() + VecI(3, 4).length() + VecI(3, 4).dot(VecI(2, 1)); }
