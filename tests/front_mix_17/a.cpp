#include <cstdio>
#include <string>
#include <type_traits>
#include <initializer_list>
// a static array of class objects stays mutable in a const member function
struct Mp { int n = 0; void add(int k) { n += k; } };
struct Sm { static Mp G[3]; int id; void reg() const { G[id].add(4); Sm::G[1].add(1); } };
Mp Sm::G[3];
// constructor from a string, a copy constructor and a checked-format template
struct Str { std::string s; Str() = default; Str(const char* p) : s(p) {} using Ch = char; };
template <class C, class... A> struct Fmt0 { const C* f; template <int N> consteval Fmt0(const C (&s)[N]) : f(s) { static_assert(sizeof...(A) < 5); } };
template <class C, class... A> using Fmt = Fmt0<C, std::type_identity_t<A>...>;
struct Act { Str t; Act(const Str& s = {}) : t(s) {} Act(const Act&) {} Act(Act&&) = default; template <class... A> Act(Fmt<Str::Ch, A...> f, A... a) : t(f.f) { t.s += "+" + std::to_string((int)sizeof...(a)); } };
struct Act2 { Str t; Act2(const Str& s = {}) : t(s) {} Act2(const Act2&) {} Act2(Act2&&) = default; };
// a key convertible both ways with deleted overloads
int chk(int v) { return v; }
struct Key { constexpr Key() = default; Key(int k) { v = (unsigned short)chk(k); } constexpr Key(unsigned short k) : v(k) {} constexpr Key(unsigned char) = delete;
	constexpr operator int() const { return v; } constexpr operator unsigned short() const { return v; } constexpr operator unsigned char() const = delete;
	constexpr bool operator==(const Key& o) const { return v == o.v; }
private: unsigned short v = (unsigned short)-1; };
namespace FB { inline constexpr Key Inv = Key(); }
struct BB { Key get(int n, int m) const { return Key(n + m); } const BB* parent = nullptr; };
Key find(const BB* p, int m) { return p && (m == 1) ? p->get(4, m) : FB::Inv; }
Key find2(const BB* p) { const Key k = p ? p->get(1, 2) : FB::Inv; return k; }
// `{}` for a reference to a class with a defaulted constructor and constrained others
template <class T> struct TOv { using C = std::conditional_t<std::is_same_v<T, std::string>, char, wchar_t>;
	template <class U = C> requires (true && sizeof(U) == 1) TOv() {}
	template <class A> requires (std::is_convertible_v<A, T>) TOv(A&& a) : s((A&&)a) {} T s; };
struct Pt { std::string r; explicit Pt(int, TOv<std::wstring> o) : r("w") {} explicit Pt(int, TOv<std::string> o) : r("n" + o.s) {} };
struct Reg { int id; }; Reg greg{5};
struct BsB { int b = 0; Reg* r; BsB(Reg& r) : r(&r) {} }; struct FBs : BsB { FBs() : BsB(greg) {} explicit FBs(const int* p) : BsB(greg) { b = *p; } explicit FBs(std::initializer_list<const int*> l) : BsB(greg) { b = 50 + (int)l.size(); } };
struct Col { int k; enum E { ND }; Col(int a, int b, E) : k(a + b) {} };
template <class T> struct AV { T* p; int n; AV() : p(nullptr), n(0) {} AV(std::initializer_list<std::remove_const_t<T>> l) : p(l.begin()), n((int)l.size()) {} };
int batch(AV<const Col> c, const FBs& a, const FBs& r) { return c.n * 1000 + c.p[0].k * 100 + a.b * 10 + r.b; }
// template arguments of a call inside a constrained overload that names a nested class
struct SP { int v; }; template <class S> struct PC { static_assert(sizeof(S) > 100); };
template <int O, class I, class S> requires ((std::is_base_of_v<PC<S>, std::decay_t<I>> || std::is_same_v<AV<const S>, std::decay_t<I>> || std::is_same_v<AV<S>, std::decay_t<I>>)) int arr(const I& i) { return O * 10 + i.n; }
template <int O, class S> requires (std::is_base_of_v<SP, std::decay_t<S>>) int arr(const AV<S>& i) { return arr<O, AV<S>, S>(i) + 1000; }
struct Ch { struct Loc : SP {}; template <int O> int go() { Loc l[2]; AV<Loc> a; a.p = l; a.n = 2; return arr<O>(a); } };
int main() {
	Sm s{2}; s.reg(); printf("%d %d\n", Sm::G[2].n, Sm::G[1].n);
	Act* a = new Act("Ren"); Act2* a2 = new Act2("Two"); Act a3(*a); printf("%s %s %s\n", a->t.s.c_str(), a2->t.s.c_str(), a3.t.s.c_str());
	BB b; printf("%d %d %d %d\n", (int)find(&b, 1), (int)find(&b, 2), (int)find2(&b), (int)find2(nullptr));
	printf("%s\n", Pt(1, {}).r.c_str());
	int seven = 7; printf("%d\n", batch({Col(1, 2, Col::ND)}, FBs(&seven), {}));
	printf("%d\n", Ch().go<3>());
}
