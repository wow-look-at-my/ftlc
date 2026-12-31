#include "trait.h"
#include "fixed.h"
int a() { return Rank<Fixed<int, 3>&>::value * 100 + Rank<Box<char>>::value; }
