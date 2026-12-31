// a.cpp holds Def.

#include <cstdio>
#include <string>
#include <type_traits>
#include <utility>
#include <atomic>
// overloads whose parameter class cannot be instantiated: no conversion needs it
struct Def { static constexpr bool Needs = true; }; struct Comp {}; struct Prim : Comp {};
template <class T, class A = Def> struct Arr { using P = std::conditional_t<A::Needs, T, char>; int n = 0; Arr() {} Arr(const T* p, int c) : n(c) {} };
struct Actor {
	template <class A, class C> int get(int, Arr<C*, A>& o) const { return 1; }
	template <class C, class A> int get(Arr<C, A>& o) const { return 2; }
	template <class T, class A> int get(Arr<T*, A>& o) const { return 3; }
	template <class A> int get(Arr<Comp*, A>& o) const { return 4; }
};
struct Item { using V = const Prim&; }; struct Item2 { using V = int; };
struct Inst {
	template <class I> int add(typename I::V v) { return 1; }
	template <class I> int add(Arr<typename I::V>& v) { return 2; }
	template <class I, class U> int add(U v) { return 3; }
	template <class I, class U> int add(Arr<U>& v) { return 4; }
};
// a private member named by a friend given through alias templates and an alias to an elaborated class
namespace N { class Lk; } namespace N { template <class T> class Sc; struct Rd; using RS = Sc<Rd>; using IS = class IScope; }
namespace N { class Lk { friend N::RS; friend N::IS; std::atomic<int> c{3}; int d = 4; };
template <class T> class Sc { public: explicit Sc(Lk& l) { r = l.d; const int* q = &l.d; r += *q; } int r; };
class IScope { public: IScope(Lk& l) { r = l.d + 1; } int r; }; }
// inheriting constructors of a template base through its own name, from a braced list
template <class F> struct V4 { F c[4]; V4(F a, F b, F d, F e) : c{a, b, d, e} {} };
struct IW { virtual ~IW() = default; virtual int w() const = 0; };
template <class B> struct JV : B, IW { JV(const B& o) : B(o) {} JV& operator=(const B& o) { *static_cast<B*>(this) = o; return *this; } int w() const override { return (int)B::c[1]; } };
struct J4 : JV<V4<float>> { using JV::JV; using JV::operator=; };
struct LM { J4 a, b; LM() : a({1, 2, 3, 4}), b(V4<float>(5, 6, 7, 8)) {} };
// `typename decltype(x)::Type` in a generic lambda, `<` before a template argument that compares
template <class T> struct Sig { using Type = T; };
template <class F> int disp(F f) { long l = 5; return f(Sig<int>{}, &l) + f(Sig<char>{}, &l); }
template <int I, int N, class T> struct Hp { static int go() { constexpr int X = I + 1; int r = I; if (X < N) r += Hp < X < N ? X : 0, N, T>::go(); return r; } };
template <int N, class T> struct Hp<0, N, T> { static int go() { constexpr int X = 1; int s = 100; if (X < N) s += Hp<X < N ? X : 0, N, T>::go(); return s; } };
template <class T> struct Hp<2, 3, T> { static int go() { return 7; } };
// captureless lambda to a function pointer parameter of a nested class
template <class T> struct Rg { struct Tr { using Fp = const void* (*)(); Tr(Fp f = nullptr) : p(f) {} Fp p; }; Tr t; Rg() : t([]() { return (const int*)&v; }) {} static inline int v = 9; Rg(int) : t([]() -> const void* { return &v; }) {} };
int main() {
	Actor a; Arr<Prim*> ps; Arr<Comp*> cs; const Actor& ca = a;
	printf("%d %d %d\n", ca.get<Prim>(ps), a.get(cs), a.get(ps));
	Inst in; Arr<Prim*> pv; Arr<int> iv; Prim p; printf("%d %d %d\n", in.add<Item2>(iv), in.add<Item2>(3), in.add<Item>(p));
	N::Lk l; printf("%d %d\n", N::Sc<N::Rd>(l).r, N::IScope(l).r);
	LM m; printf("%d %d\n", m.a.w(), m.b.w()); m.a = V4<float>(0, 11, 0, 0); printf("%d\n", m.a.w());
	printf("%d\n", disp([](auto s, const auto* q) -> int { using Ty = typename decltype(s)::Type; return (int)sizeof(Ty) + (int)*q; }));
	printf("%d\n", Hp<0, 3, char>::go());
	Rg<int> r2(1); printf("%d\n", *(const int*)r2.t.p());
}
