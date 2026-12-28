#include "h.h"

static int twice(int x) { return 3 * x; }

namespace {
struct Local {
    static constexpr int k = 5;
    int g(int x) { return twice(x); }
    static const char* name() { return "b"; }
};
struct Deep : Left<Local> {
    const char* who() const override { return "deep"; }
};
}

void make_b() {
    made[2] = new Holder<Local>;
    made[3] = new Deep;
    fns[2] = [](auto v) { return twice(v) + 300; };
    raws[1] = twice;
}
