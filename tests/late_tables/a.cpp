#include "h.h"

static int twice(int x) { return 2 * x; }

namespace {
struct Local {
    int g(int x) { return twice(x); }
    static const char* name() { return "a"; }
};
struct Other {
    virtual int l() { return twice(4); }
};
struct Pair : Other, Holder<Local> {
    int f(int x) override { return twice(x) + 1; }
    const char* who() const override { return "pair"; }
};
struct Buf {
    void* p = nullptr;
    long pad[3] = {};
    template <class X>
    int operator()(X x) const { return twice(x) + 100; }
};
}

void make_a() {
    made[0] = new Holder<Local>;
    made[1] = new Pair;
    fns[0] = Buf{};
    fns[1] = [](auto v) { return twice(v) + 200; };
    raws[0] = twice;
}
