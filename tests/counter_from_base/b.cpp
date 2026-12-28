static_assert(__COUNTER__ == 0);
static_assert(__COUNTER__ == 1);
#include "two.h"
namespace {
struct Own {
    static constexpr int Start = __COUNTER__;
    static constexpr int after = __COUNTER__ - Start;
};
struct Mine {
    NUMBERED();
    FIELD(7);
    FIELD(8);
};
}
int b() { return printf("%d %d %d %d\n", one(), two(), Own::after, Mine::Field<1>::upto); }
