// a.cpp holds Vw.

#include <cstdio>
#include <initializer_list>
#include <type_traits>
#include <utility>
#include <tuple>
// a list of const elements
template <class T> struct Vw { T* p; int n; constexpr Vw() : p(nullptr), n(0) {} constexpr Vw(T* p, int n) : p(p), n(n) {}
	template <class O> requires (sizeof(O) > 200) constexpr Vw(O&& o) : p(o.p), n(o.n) {}
	constexpr Vw(std::initializer_list<T> l) requires std::is_const_v<T> : p(l.begin()), n((int)l.size()) {} };
enum E1 : unsigned char { X, Y = 5, Z }; enum class E2 : unsigned char { X, Y = 5, Z }; struct Pr { int a, b; };
int cnt(E1 e, const Vw<const E1>& v, const char* t) { int s = e; for (int i = 0; i < v.n; ++i) s = s * 10 + (int)v.p[i]; return s; }
int cn2(const Vw<const E2>& v) { int s = 0; for (int i = 0; i < v.n; ++i) s = s * 10 + (int)v.p[i]; return s; }
int cn3(Vw<const Pr> v) { int s = 0; for (int i = 0; i < v.n; ++i) s = s * 10 + v.p[i].a * v.p[i].b; return s; }
template <class A> int tcn(A) { return cn2(Vw<const E2>({ E2::Y, E2::Z })); }
// a static array of a class template with a constexpr constructor
template <class K, class V> struct Mp { K k{}; V v{}; constexpr Mp() = default; void Add(K a, V b) { k += a; v += b; } };
enum Pl { P0, P1, PN }; struct Smp { static Mp<int, long> G[PN]; Pl get() const { return P1; } void reg() { G[get()].Add(3, 4); } void unreg() const { G[get()].Add(1, 1); } };
Mp<int, long> Smp::G[PN];
// a temporary made from `this` as a whole statement
struct Tmp { Tmp(struct Own* o, int* s = nullptr); ~Tmp(); }; struct Own { int c = 0; void go() { if (c < 100) { Tmp(this); } Tmp(this); } };
Tmp::Tmp(Own* o, int*) { ++o->c; } Tmp::~Tmp() { printf("~Tmp\n"); }
// constructor arguments through a nested alias
template <class T> struct Bd { T v; bool inc; static Bd Inclusive(const T& v) { return {v, true}; } };
template <class T> struct Rn { using BoundsType = Bd<T>; Bd<T> a, b; Rn(const BoundsType& a, const BoundsType& b) : a(a), b(b) {} int w() const { return b.v - a.v; } }; using IRn = Rn<int>;
int rng(int lo, int hi) { const int l = lo, u = hi; IRn r(IRn::BoundsType::Inclusive(l), IRn::BoundsType::Inclusive(u)); return r.w(); }
// `typename C::nested&` of a dependent class as an unnamed-looking parameter
template <class C> struct Vc { C& c; bool t(double a, double& b, const typename C::Info& r) const; template <class V> inline bool u(V& v, double x, typename C::Info& r) const; };
template <class C> bool Vc<C>::t(double a, double& b, const typename C::Info& r) const { b = a + r.k; return true; }
template <class C> template <class V> inline bool Vc<C>::u(V& v, double x, typename C::Info& r) const { v = x + r.k; return true; }
struct Cn { struct Info { int k = 2; }; };
// base assignment operators named with a space, a member called Move
struct Sk { Sk() = default; Sk(Sk&& r) { mv(std::move(r)); } Sk& operator = (Sk&& r) { mv(std::move(r)); return *this; } int s = 0; private: void mv(Sk&& r) { std::swap(s, r.s); } Sk(const Sk&) = delete; Sk& operator = (const Sk&) = delete; };
struct Per { Per() = default; Per(Sk i) : k(std::move(i)) {} int g() const { return k.s; } private: Sk k; };
struct Tls : Per { Tls() = default; Tls(Tls&& r) { Move(std::move(r)); } Tls& operator = (Tls&& r) { return Move(std::move(r)); } Tls(Sk i) : Per(std::move(i)) {} protected: Tls& Move(Tls&& r); };
Tls& Tls::Move(Tls&& r) { Per::operator = (std::move(r)); return *this; }
// a local class naming an enumerator of its base in the body
struct IStat { enum { SC = 6 }; virtual ~IStat() {} virtual int f(int (&o)[SC]) const = 0; };
int locc() { struct L : public IStat { static_assert(SC == 6); virtual int f(int (&o)[SC]) const { return (int)(sizeof(o) / sizeof(int)) + SC; } int m[SC]; } l; int a[6]; return l.f(a); }
// specializations deduced from the return type
struct Nl { int i; };  struct Ldr { template <class T> T Load(); template <class T> static T LoadS(); };
template <> Nl Ldr::Load<>() { return {4}; } template <> long Ldr::Load<>() { return 5; }
template <class T> T FreeL(); template <> Nl FreeL<Nl>() { return {6}; } template <> int FreeL() { return 7; }
// a conditional template argument at the start of a statement
template <int I, int N, class T> struct Hp { static void Reset(T& t) { t += I; constexpr int NextType = I + 1; if (NextType < N) { Hp < NextType < N ? NextType : 0, N, T >::Reset(t); } } };
template <int N, class T> struct Hp<0, N, T> { static void Reset(T& t) { t += 100; constexpr int NextType = 1; if (NextType < N && t < 150) { Hp < NextType < N ? NextType : 0, N, T >::Reset(t); } } };
int main() {
	printf("%d %d %d %d %d\n", cnt(Y, { X, Y, Z }, "q"), cn2({ E2::Y, E2::Z }), cn2({ E2::Y }), tcn(1), cn3({ {1, 2}, {3, 1} }));
	Smp s; s.reg(); s.unreg(); printf("%d %d\n", Smp::G[1].k, (int)Smp::G[1].v);
	Own o; o.go(); printf("%d\n", o.c); printf("%d\n", rng(3, 9));
	Cn c; Vc<Cn> v{c}; Cn::Info in; double d = 0; float f = 0; v.t(1, d, in); v.u(f, 5, in); printf("%g %g\n", d, f);
	Sk k; k.s = 8; Tls t1(std::move(k)), t2; t2 = std::move(t1); printf("%d %d\n", t1.g(), t2.g());
	printf("%d\n", locc()); Ldr l; printf("%d %ld %d %d\n", l.Load<Nl>().i, l.Load<long>(), FreeL<Nl>().i, FreeL<int>());
	int z = 0; Hp<0, 4, int>::Reset(z); printf("%d\n", z);
}
