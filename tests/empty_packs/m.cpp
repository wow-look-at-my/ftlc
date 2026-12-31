#include "w.h"
#include <cstdio>
int first();
int second();
int main() { std::printf("%d %d %d\n", first(), second(), Wrapper<char>::call([](int n) { return n + 3; })); }
