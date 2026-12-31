#include <cstdio>
struct D { int v; const char* s; };
namespace {
extern const D one;
extern const D two;
}
int sum() { return one.v + two.v; }
namespace {
const D one = {4, "x"};
const D two = {3, "y"};
}
int main() { std::printf("%d %s%s\n", sum(), one.s, two.s); }
