// a.cpp holds tr.

#include <cstdio>
#include <type_traits>
#include <initializer_list>
// using-declarations of a name that is a function and a used template
namespace tr { namespace fb { template <class T> struct TT { T a, b; }; template <class T> int andnot(const TT<T>&, const TT<T>&) { return 1; } template <class T> int rs(const TT<T>&) { return 10; } }
namespace s { struct F1 { float d; }; inline int andnot(const F1&, const F1&) { return 2; } inline int rs(const F1&) { return 20; } using F2 = fb::TT<F1>; using fb::andnot; using fb::rs; }
namespace c { struct F3 { float d; }; inline int andnot(const F3&, const F3&) { return 3; } inline int rs(const F3&) { return 30; } using fb::andnot; using fb::rs; }
using s::andnot; using s::rs; using c::andnot; using c::rs; }
template <class T> int use(T& s) { const T z{}; return tr::andnot(z, s) + tr::rs(s); }
// a class template first completed inside the declarator of a static array
template <class T> struct Mp { T v; constexpr static bool bb = true; const T& at() const { return v; } void add(T x) { v += x; } friend const Mp& idm(const Mp& m) { return m; } template <class U> Mp& operator=(const Mp<U>& o); static const T z; const int w = 3; };
struct A1 { static Mp<char> G[4]; static Mp<short> H[2], *P; static Mp<long> K; volatile Mp<unsigned>* q; static Mp<int> L[sizeof(Mp<int>)]; void go() { G[1].add(2); H[1].add(3); K.add(1); L[2].add(4); } };
static_assert(std::is_same_v<decltype(A1::G), Mp<char>[4]> && std::is_same_v<decltype(A1::H), Mp<short>[2]> && std::is_same_v<decltype(A1::L), Mp<int>[8]>);
Mp<char> A1::G[4]; Mp<short> A1::H[2]; Mp<long> A1::K; Mp<int> A1::L[8];
int main() { tr::s::F1 f{}; tr::c::F3 g{}; tr::fb::TT<int> h{}; tr::s::F2 k{}; printf("%d %d %d %d\n", use(f), use(g), use(h), use(k)); A1 a; a.go(); printf("%d %d %d %d\n", A1::G[1].v, A1::H[1].v, (int)A1::K.v, A1::L[2].v); }
