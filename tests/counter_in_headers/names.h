#pragma once
#include "join.h"
COUNTED_TYPE(__COUNTER__, 3)
COUNTED_TYPE(__COUNTER__, 3)
inline int in_names() {
    int JOIN(local_, __COUNTER__) = 4;
    return sizeof(int) + 1;
}
