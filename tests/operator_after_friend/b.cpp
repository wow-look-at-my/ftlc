#include "q.h"
#include <sys/stat.h>
// The operator of this unit is found although another unit has a hidden friend with the name.
inline __attribute__((always_inline)) bool operator<(const FBox& a, const FBox& b) { return a.o < b.o; }
struct S {
    template <class F> static int go(F f) { return f(Info{{1, 2}, 3}, Info{{2, 2}, 3}); }
    int f();
};
int S::f() {
    return go([](const Info& l, const Info& r) {
        if (l.b == r.b) return l.k < r.k;
        return l.b < r.b;
    });
}
namespace { int links() { struct stat s{}; return stat("/", &s) == 0 && s.st_nlink > 0; } }
int second() { return S().f() + links(); }
