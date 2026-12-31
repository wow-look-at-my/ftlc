#include "q.h"
#include <sys/stat.h>
namespace {
struct P {
    int x;
    explicit P(int n) : x(n) {}
    friend bool operator<(const P& a, const P& b) { return a.x < b.x; }
};
}
// The type of the system header, not a new one in this namespace.
namespace { bool is_dir(struct stat& s) { return S_ISDIR(s.st_mode); } }
int first() {
    struct stat s;
    return P(1) < P(2) && stat("/", &s) == 0 && is_dir(s);
}
