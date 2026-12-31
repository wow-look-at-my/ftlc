#include <cstddef>
#include <cstdio>
struct S { int n; long a[6]; };
template <int N> constexpr size_t at = offsetof(S, a[N]);
constexpr int k = 2;
static_assert(offsetof(S, a[k + 1]) == 32 && at<4> == 40);
unsigned f(unsigned i) { return static_cast<unsigned>(offsetof(S, a[i])); }
int main(int c, char**) { printf("%u %u %zu\n", f(c), f(c + 4), at<0>); }
