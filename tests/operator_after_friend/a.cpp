#include "q.h"
namespace {
struct P {
    int x;
    explicit P(int n) : x(n) {}
    friend bool operator<(const P& a, const P& b) { return a.x < b.x; }
};
}
int first() { return P(1) < P(2); }
