#include "h.h"
#include "part.inl"
int first() {
    Commands c;
    Array<int> a{1};
    return copy_to(c, a, 2u);
}
