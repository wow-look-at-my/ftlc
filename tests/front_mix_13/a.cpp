// a.cpp holds Pi.

#include <cstdio>
#include <utility>
// `X p(Y(this))` is an object when Y(this) cannot declare a parameter
struct Pi { const void* p; int i; explicit Pi(const void* p, int i = 1) : p(p), i(i) {} };
struct Pp { int n; explicit Pp(const Pi& x) : n(x.i) {} };
struct Pr { int visit() const { Pp Path(Pi(this)); return Path.n; } };
// qualified static functions of a member alias as constructor arguments
template <class T> struct Bd { T v; bool inc; static Bd Inclusive(const T& v) { return Bd{v, true}; } static Bd Exclusive(const T& v) { return Bd{v, false}; } };
template <class T> struct Rg { using BT = Bd<T>; BT lo, hi; Rg(BT l, BT h) : lo(l), hi(h) {} };
typedef Rg<int> IR;
int rng(int a, int b) { IR r(IR::BT::Inclusive(a), IR::BT::Exclusive(b)); return r.lo.v * 10 + r.hi.v + r.hi.inc; }
// ?: with wrapper classes that convert one way
struct Bs {}; struct Dv : Bs {};
template <class T> struct Sub { const char* c = nullptr; Sub() = default; Sub(const char* c) : c(c) {} template <class U> requires std::is_convertible_v<U*, T*> Sub(const Sub<U>& o) : c(o.c) {} operator const char*() const { return c; } };
Sub<Bs> dfl() { return Sub<Bs>("dflt"); }
Sub<Bs> pick(Sub<Dv> u) { return u ? u : dfl(); }
// a lambda whose parameter binds a reference exactly picks one overload
struct Store {
	template <class F> struct FR; template <class R, class... A> struct FR<R(A...)> { void* o; R (*f)(void*, A...); template <class L> requires requires(L& l, A... a) { { l(a...) } -> std::same_as<R>; } FR(L&& l) : o((void*)&l), f([](void* o, A... a) -> R { return (*(std::remove_reference_t<L>*)o)(a...); }) {} R operator()(A... a) const { return f(o, a...); } };
	int Up(int k, FR<bool(long&)> f) { long x = k; f(x); return (int)x; }
	int Up(int k, FR<bool(double&)> f) { double x = k; f(x); return (int)x + 100; }
	int Up(int k, FR<bool(const char*&)>) { return 0; }
};
// braces for an array view of one element, and an empty brace for a defaulted class
struct El { int i; }; struct Bits { int b = 0; Bits() = default; Bits(int x) : b(x) {} };
template <class T> struct View { const T* d; int n; View() : d(nullptr), n(0) {} View(std::initializer_list<T> l) : d(l.begin()), n((int)l.size()) {} template <class O> requires (sizeof(O) > 8) View(const O& o) : d(o.d), n(o.n) {} };
int batch(View<const El> v, const Bits& add, const Bits& rem) { return v.n * 100 + add.b * 10 + rem.b; }
int main() {
	printf("%d %d %s %s\n", Pr().visit(), rng(3, 4), (const char*)pick(Sub<Dv>()), (const char*)pick(Sub<Dv>("u")));
	Store s; printf("%d %d\n", s.Up(4, [](long& x) { ++x; return true; }), s.Up(4, [](double& x) { x *= 2; return true; }));
	printf("%d\n", batch({El{3}}, Bits(4), {}));
}
