#include "two.h"
namespace {
struct Own : One {
    static constexpr int after = __COUNTER__ - Base;
};
struct Mine {
    NUMBERED();
    FIELD(7);
    FIELD(8);
};
}
int a() { return printf("%d %d %d %d\n", one(), two(), Own::after, Mine::Field<1>::upto); }
