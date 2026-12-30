// a.cpp holds Bx.

#include <cstdio>
#include <cstddef>
#include <type_traits>
#include <tuple>
// a cast gives a prvalue without const
struct Bx { int k = 0; Bx& grow(int n) { k += n; return *this; } };
struct Cv { Bx b; const Bx get() const { return b; } const Bx& ref() const { return b; } };
// argument-dependent lookup finds an overload for a class that is only declared
template <class T> const char* meta(const T*) { return "generic"; }
template <class T> struct Help { static const char* get() { return meta((T*)nullptr); } };
template <class T> struct Bind { const char* m; Bind() : m(Help<T>::get()) {} };
class Fwd; const char* meta(const Fwd* p);
template <class T> struct Ref2 { Bind<T> b; };
Ref2<Fwd> mk() { return Ref2<Fwd>(); }
class Fwd2; const char* meta(const Fwd2* p);
const char* meta(const Fwd*) { return "fwd"; }
const char* meta(const Fwd2*) { return "fwd2"; }
// members named in unevaluated operands and offsetof inside the class
struct Sh { char c; int slot; static size_t at() { return offsetof(Sh, slot); } static constexpr size_t n = sizeof(slot); using T = decltype(slot);
	static int idx(int i) { switch (i) { case __builtin_offsetof(Sh, slot): return 1; } return 0; } };
// variable template of a class with a base
template <class T> struct VT { void (*a)(void*, const T&); constexpr VT(void (*a)(void*, const T&)) : a(a) {} };
template <class T, class S> struct RVT : VT<T> { S (*num)(const void*); constexpr RVT(void (*a)(void*, const T&), S (*n)(const void*)) : VT<T>(a), num(n) {} };
template <class T, class C> struct Imp { static void add(void* p, const T& v) { ((C*)p)->add(v); } };
template <class S, class C> struct Imn { static S num(const void* p) { return ((const C*)p)->num(); } };
template <class T, class S, class C> constexpr RVT<T, S> GR(&Imp<T, C>::add, &Imn<S, C>::num);
struct Cn { int t = 0, n = 0; void add(int v) { t += v; ++n; } long num() const { return n; } };
template <class T, class S = int> struct Ref { template <class C> Ref(C& c) : v(&GR<T, S, C>), p(&c) {} const RVT<T, S>* v; void* p; };
template <class T> struct RB { const VT<T>* v; void* p; RB(const VT<T>* v, void* p) : v(v), p(p) {} };
template <class T, class S = int> struct RD : RB<T> { template <class C> requires (!std::is_base_of_v<RD, C>) RD(C& c) : RB<T>(&GR<T, S, C>, &c) {} S num() { return ((const RVT<T, S>*)this->v)->num(this->p); } };
int main() {
	Cv c; printf("%d %d %d\n", Bx(c.get()).grow(3).k, Bx(c.ref()).grow(4).k, static_cast<Bx>(c.ref()).grow(5).k);
	printf("%s %s %s\n", mk().b.m, Bind<Fwd2>().m, Bind<int>().m);
	printf("%d %d %d %d\n", (int)Sh::at(), (int)Sh::n, (int)std::is_same_v<Sh::T, int>, Sh::idx(4));
	Cn n; Ref<int, long> r(n); r.v->a(r.p, 4); r.v->a(r.p, 5); printf("%d %ld\n", n.t, r.v->num(r.p)); RD<int, long> d(n); printf("%ld\n", d.num());
}
