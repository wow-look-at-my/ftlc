// a.cpp holds Arr.

#include <cstdio>
#include <type_traits>
#include <cstdint>
#include <initializer_list>
#include <string>
// explicit specialisation of one of several member templates, written inside a template and after a class
template <class T> struct Arr { T* p; int n; };
struct Item { using FV = int; static int sz() { return 1; } };
struct Q {
	template <class TI> int Add(typename TI::FV v) { return v; }
	template <class TI> int Add(Arr<typename TI::FV>& c) { return c.n; }
	template <class TI, class TV> int Add(TV v) { return Add<TI>((typename TI::FV)v) + 100; }
	template <class TI, class TV> int Add(Arr<TV>& c) { return c.n + 200; }
};
struct Vc { float x; explicit operator int() const { return (int)x; } };
template <> int Q::Add<Item, Vc>(Vc v);
template <> int Q::Add<Item, Vc>(Vc v) { return (int)v.x + 1000; }
struct Nm { int i; }; struct Pth { int i; }; struct Id { int i; };
template <int V, class Ar> struct Ld {
	Ar& ar;
	template <class T> T Load() { T t{}; t.i = ar.next(); return t; }
	template <class T> void Skip() { (void)Load<T>(); }
	template <> Id Load<Id>() { return Id{Load<Nm>().i * 2}; }
	template <> Pth Load() { if constexpr (V > 1) return Pth{Load<Nm>().i * 3}; else return Pth{0}; }
	template <> void Skip<Id>() { ar.next(); ar.next(); }
};
struct Ar { int k = 0; int next() { return ++k; } };
// {} for one of constructors
template <class S> struct Ov { static constexpr bool narrow = std::is_same_v<S, std::string>;
	Ov() requires narrow : s("dflt") {} Ov(const S& s) : s(s) {} S s; };
struct Path2 { std::string r; explicit Path2(int, Ov<std::wstring>) : r("wide") {} explicit Path2(int, Ov<std::string> o) : r(o.s) {} explicit Path2(int) : r("one") {} };
// friend templates declared before the class; const and non-const pointer overloads
struct NR; template <class> struct TN;
template <class T, class = std::enable_if_t<std::is_enum_v<T>>> TN<T>* Cast(NR* r);
template <class T, class = std::enable_if_t<std::is_enum_v<T>>> const TN<T>* Cast(const NR* r);
struct NR { int k = 1; private: int sec = 9;
	template <class T, class> friend TN<T>* Cast(NR* r) { return r && r->sec == 9 ? static_cast<TN<T>*>(r) : nullptr; }
	template <class T, class> friend const TN<T>* Cast(const NR* r) { return r ? static_cast<const TN<T>*>(r) : nullptr; } };
template <class T> struct TN : NR { T t; };
template <class To, class From> To* Cast(From* f) { return static_cast<To*>(f); }
enum class En { X };
// ?: of a class and a null constant
struct Hn { uint64_t h = 0; Hn() {} explicit Hn(uint64_t v) : h(v) {} Hn(const Hn& o) : h(o.h) {} Hn(const wchar_t* s) : h(s ? 1 : 77) {} Hn(const std::string& s) : h(2) {} };
struct Ty { Hn hn{5}; const Hn& get() const { return hn; } };
struct Use { Hn n; Use(Ty* t) : n(t ? t->get() : 0) {} };
// a key with a deleted overload
struct Key { constexpr Key() = default; Key(int k) : k((unsigned short)k) {} constexpr Key(unsigned short k) : k(k) {} constexpr Key(unsigned char) = delete; constexpr operator int() const { return k; } constexpr bool operator==(const Key& o) const { return k == o.k; } unsigned short k = 0xffff; };
inline constexpr Key Inv = Key();
struct BB { Key get(int n) const { return Key(n); } };
Key fk(const BB* b) { return b ? b->get(4) : Inv; }
Key fk2(const BB* b, bool c) { const Key k = b && c ? b->get(6) : Inv; return k; }
// variable template with constructor arguments that are member function addresses
template <class T> struct VT { void (*a)(void*, const T&); constexpr VT(void (*a)(void*, const T&)) : a(a) {} };
template <class T, class S> struct RVT : VT<T> { S (*num)(const void*); constexpr RVT(void (*a)(void*, const T&), S (*n)(const void*)) : VT<T>(a), num(n) {} };
template <class T, class C> struct Imp { static void add(void* p, const T& v) { ((C*)p)->add(v); } };
template <class S, class C> struct Imn { static S num(const void* p) { return ((const C*)p)->num(); } };
template <class T, class C> constexpr VT<T> GV(&Imp<T, C>::add);
template <class T, class S, class C> constexpr RVT<T, S> GR(&Imp<T, C>::add, &Imn<S, C>::num);
struct Cn { int t = 0, n = 0; void add(int v) { t += v; ++n; } long num() const { return n; } };
template <class T, class S = int> struct Ref { template <class C> Ref(C& c) : v(&GR<T, S, C>), p(&c) {} void add(const T& t) { v->a(p, t); } S num() { return v->num(p); } const RVT<T, S>* v; void* p; };
int main() {
	Q q; Arr<int> a{nullptr, 7}; Arr<Vc> av{nullptr, 8};
	printf("%d %d %d %d %d\n", q.Add<Item>(3), q.Add<Item>(a), q.Add<Item>(2.5), q.Add<Item>(av), q.Add<Item>(Vc{4}));
	Ar ar; Ld<2, Ar> l{ar}; printf("%d ", l.Load<Nm>().i); printf("%d ", l.Load<Id>().i); printf("%d ", l.Load<Pth>().i); l.Skip<Id>(); l.Skip<Nm>(); printf("%d\n", ar.k);
	printf("%s %s\n", Path2(1, {}).r.c_str(), Path2(1).r.c_str());
	TN<En> tn; NR* nr = &tn; const NR* cn = nr; printf("%d %d %d\n", Cast<En>(nr) == &tn, Cast<En>(cn) == &tn, Cast<NR>(&tn) == nr);
	Ty ty; printf("%d %d\n", (int)Use(&ty).n.h, (int)Use(nullptr).n.h);
	BB b; printf("%d %d %d %d\n", (int)fk(&b), (int)fk(nullptr), (int)fk2(&b, true), (int)fk2(&b, false));
	Cn c; Ref<int, long> r(c); r.add(4); r.add(5); printf("%d %ld\n", c.t, r.num());
}
