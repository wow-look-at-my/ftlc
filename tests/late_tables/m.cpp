#include "h.h"

Base* made[4];
Fn fns[3];
Raw raws[2];

int main() {
    make_a();
    make_b();
    std::printf("%d\n", all(1));
    for (Base* b : made) std::printf("%s %d\n", b->who(), typeid(*b) == typeid(*made[0]));
    for (Fn& f : fns) {
        Fn copy = f;
        std::printf("%d\n", copy(7));
    }
    for (Raw r : raws) std::printf("%d\n", r(7));
    for (Base* b : made) delete b;
}
