#include "h.h"
#include <cstdio>
int main(int argc, char **) {
    for (int k = argc - 1; k < 8; ++k) {
        Root *r = make(k);
        D *d = dynamic_cast<D *>(r);
        std::printf(" %d/%d/%d/%d", r->id(), r->twice(), r->self() == r, d ? d->self()->extra : 0);
        delete r;
    }
    std::printf(" .\n");
    for (int k = argc - 1; k < 4; ++k) std::printf(" %d", make_side(k)->side());
    for (int k = argc - 1; k < 5; ++k) std::printf(" %d", make_v(k)->v());
    std::printf(" .\n");
}
