#define release own_release
#include "s.h"
#undef release
#include "size.h"
int two() {
    Memory_ m{nullptr, 5};
    StreamRec s{6, &m};
    Stream p = &s;
    return size_of(p) * size_of_ref(s) * p->memory->own_release;
}
