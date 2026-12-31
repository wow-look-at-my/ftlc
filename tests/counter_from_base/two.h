#pragma once
#include "one.h"
struct Two {
    NUMBERED();
    FIELD(3);
    struct Inner {
        NUMBERED();
        FIELD(4);
        FIELD(5);
    };
    FIELD(6);
};
inline int two() { return Two::Field<1>::upto * 100 + Two::Inner::Field<1>::upto; }
