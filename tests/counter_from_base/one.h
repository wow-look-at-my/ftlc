#pragma once
#include "numbered.h"
struct One {
    NUMBERED();
    FIELD(1);
    FIELD(2);
};
inline int one() { return One::Field<1>::upto * 100 + sizeof(One); }
