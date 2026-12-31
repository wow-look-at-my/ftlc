#include <type_traits>
extern "C" int printf(const char*, ...); struct W1 { int k; };
template <class S, std::enable_if_t<std::is_scalar_v<S>>* = nullptr> inline unsigned GetH(S v) { return (unsigned)v; } inline unsigned GetH(const W1& w) { return w.k; }
namespace O { struct A { W1 w; explicit A(const char*) {} A(int, int k) : w{k} {} }; using ::GetH; inline unsigned GetH(const A& a) { return GetH(a.w) + 1; }
template <class T> struct M { unsigned h(const T& t) { return GetH(t); } unsigned g(int k) { return GetH(k); } }; }
namespace P { struct A {}; using ::GetH; unsigned GetH(const A&) { return 9; } unsigned f(int x) { return GetH(x) + GetH(A{}) + GetH(W1{3}); } }
int main() { printf("%u %u %u %u %u\n", O::M<int>().h(4), O::M<O::A>().h({1, 5}), O::M<O::A>().g(6), P::f(20), O::GetH(8)); }
