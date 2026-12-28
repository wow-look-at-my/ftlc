#include <cstdio>
#include <functional>
extern "C" int call_chosen(void);
static int twice(unsigned *p) { return int(*p) * 2; }
int apply(const std::function<int(unsigned *)> &f, unsigned v) { return f(&v); }
int main() { std::printf("%d %d %d\n", apply(twice, 4), apply([](unsigned *p) { return int(*p); }, 3), call_chosen()); }
