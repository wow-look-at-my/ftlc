#include "size.h"
int size_of(Stream s) { return s->size; }
int one() {
    Memory_ m{nullptr, 4};
    StreamRec s{1, &m};
    Stream p = &s;
    return size_of(p) + size_of_ref(s) + p->memory->release;
}
