#define A1
#define A2
#define A3
#include <type_traits>
extern "C" int printf(const char*, ...); struct W1 { int k; }; struct W2 { W1 a; };
#ifdef A1
unsigned GetH(const W1&);
#endif
namespace O { enum class ES : unsigned char { A, B }; template <class T> struct Id { ES s() const { return ES::B; } int h() const { return 10; } W2 w() const { return {{100}}; } }; }
template <class S, std::enable_if_t<std::is_scalar_v<S>>* = nullptr> inline unsigned GetH(S v) { return (unsigned)v; }
#ifndef A1
unsigned GetH(const W1&);
#endif
template <class T> unsigned GetH(const T* const* p) { return 3; }
inline unsigned GetH(const W2& w) { return GetH(w.a); }
#ifdef A2
namespace O { struct Q {}; unsigned GetH(const Q&); }
#endif
namespace O { template <class I> inline unsigned GetH(const Id<I>& i) { using ::GetH; return GetH(i.s()) + GetH(i.h()) + GetH(i.w()); } struct Tg; unsigned z(Id<Tg> i) { return GetH(i); } }
#ifdef A3
using O::GetH; struct R { O::Id<int> v; friend unsigned GetH(const R& r) { return GetH(r.v); } };
#endif
unsigned GetH(const W1& w) { return w.k; } int main() { printf("%u\n", O::z({})); }
