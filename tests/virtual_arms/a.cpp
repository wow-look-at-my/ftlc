#include "h.h"
struct Own : D { int twice() const override { return -1; } };
Root *make(int k) {
    switch (k) {
        case 0: return new A;
        case 1: return new B;
        case 2: return new C;
        case 3: return new D;
        case 4: return new E;
        case 5: return new F;
        case 6: return new G;
        default: return new Own;
    }
}
Side *make_side(int k) {
    if (k == 0) return new Side;
    if (k == 1) return new E;
    if (k == 2) return new F;
    return new G;
}
V *make_v(int k) {
    if (k == 0) return new V;
    if (k == 1) return new V1;
    if (k == 2) return new V2;
    if (k == 3) return new V3;
    return new V4;
}
