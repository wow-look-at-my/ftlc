#include "w.h"
int second() {
    return Wrapper<int>::call([](int n) { return n + 2; }) + Wrapper<int, int, long>::call([](int n) { return n; }, 1, 2l);
}
