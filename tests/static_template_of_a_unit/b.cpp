#include "h.h"
namespace N::P {
template <class T> int copy_to(Commands& c, const Array<T>& a, int n) { return c.n + a.at + n * 10; }
struct S {
    template <class T> int go(Array<T>& a, const int n) {
        Commands c;
        return copy_to(c, a, n);
    }
};
}
int second() {
    Array<unsigned char> a{3};
    return N::P::S().go(a, 4);
}
