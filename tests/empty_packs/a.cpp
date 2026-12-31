#include "w.h"
int first() { return Wrapper<void>::call([](int n) { return n + 1; }); }
