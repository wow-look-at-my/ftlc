#include <cstdio>
#include <vector>
#include <tuple>
#include <type_traits>
#include <functional>
#include <initializer_list>
// qualified call through using-directives onto functions mixed with a used template
namespace tr { namespace fb { template <class T> struct TT { T a, b; }; template <class T> int andnot(const TT<T>&, const TT<T>&) { return 1; } template <class T> int rs(const TT<T>&) { return 10; } }
namespace s { struct F1 { float d; }; inline int andnot(const F1&, const F1&) { return 2; } inline int rs(const F1&) { return 20; } using fb::andnot; using fb::TT; }
namespace a { struct F2 { float d; }; inline int andnot(const F2&, const F2&) { return 3; } inline int rs(const F2&) { return 30; } using fb::andnot; } }
namespace tr { using namespace s; using namespace a; using namespace fb; }
template <class T> int use(T& s) { const T z{}; return tr::andnot(z, s) + tr::rs(s); }
// an explicit specialization of a constructor through an alias, only declared first
struct Trk { int k; Trk(const int* p, const std::function<bool(int)>& f = {}) : k(p ? *p : -1) {} };
template <class T, class U = long> struct Regi { Trk t; Regi() : t([]() { return T(); }) {} ~Regi() {} int go() const; int k() const { return t.k; } };
struct Fr {}; using FReg = Regi<Fr>; template <> FReg::Regi(); template <> int FReg::go() const; extern const int seven;
template <> FReg::Regi() : t(&seven, [](int x) { return x > 1; }) {} template <> int FReg::go() const { return t.k + 1; } const int seven = 7;
// a static and a non-static member function in one overload set
struct Wm { static void on(int*, bool a, bool b) { printf("static %d %d\n", a, b); } void on(bool, bool) {} void up() {} static void up(int* p) { printf("up %d\n", *p); } void go(int* p); };
template <class F, class... V> struct SI; template <class R, class... P, class... V> struct SI<R(P...), V...> { using Fp = R (*)(P..., V...); };
template <class... P> struct Dg { template <class... V> void add(typename SI<void(P...), std::decay_t<V>...>::Fp f, V&&... v) { fn = [=](P... p) { f(p..., v...); }; } std::function<void(P...)> fn; };
void Wm::go(int* p) { Dg<int*, bool, bool> d; d.add(&Wm::on); d.fn(p, true, false); Dg<int*> e; e.add(&Wm::up); e.fn(p); Dg<int*, bool> g; g.add(&Wm::on, true); g.fn(p, false); }
// a template argument of a base class whose body cannot be instantiated
template <int R> struct Rs { static_assert(R != 8, "unsupported"); static constexpr int get() { return R; } };
template <class T, class Rp> struct Impl { T v{}; int r() const { return Rp::get(); } template <class U> bool same(const U& u) const { return v == u; } ~Impl() { } Impl() {} Impl(Impl&& o) : v(o.v) {} };
template <class T, int R> struct Man : Impl<T, Rs<R>> { using Impl<T, Rs<R>>::Impl; ~Man() = default; Man() = default; Man(Man&&) = default; };
template <class E> void kill(E* e, int n) { if constexpr (!std::is_trivially_destructible_v<E>) for (int i = 0; i < n; ++i) { typedef E Td; e[i].Td::~Td(); } }
struct Hold { std::vector<Man<int, 8>> v; Man<int, 8>* p = nullptr; ~Hold() { kill(p, 0); } };
// `{}` for a class whose default constructor comes with explicit list constructors
struct Ba { Ba() = default; int n = 3; }; template <class T> struct Bs : Ba { Bs() = default; Bs(const Bs&) = default; Bs(Bs&&) = default; Bs& operator=(const Bs&) = default; explicit Bs(const T* p) { n = 10; } explicit Bs(const T& t) : Bs(&t) {} explicit Bs(std::initializer_list<const T*> l) { n = 50 + (int)l.size(); } explicit Bs(int b) { n = b; } Bs(Ba&& s) { n = s.n + 100; } Bs(const Ba& s) { n = s.n + 200; } };
template <class T> struct Vw { T* p; int n; Vw(T* p, int n) : p(p), n(n) {} Vw(std::initializer_list<T> l) requires std::is_const_v<T> : p(l.begin()), n((int)l.size()) {} template <class U> requires std::is_convertible_v<U(*)[], T(*)[]> Vw(const Vw<U>& o) : p(o.p), n(o.n) {} };
struct Mg { int bat(Vw<const long> c, const Bs<char>& a, const Bs<char>& r) { return c.n * 10000 + a.n * 100 + r.n; } };
int main() {
	tr::F1 f{}; tr::F2 g{}; tr::TT<int> h{}; printf("%d %d %d\n", use(f), use(g), use(h));
	FReg r; printf("%d %d\n", r.k(), r.go()); Wm w; int five = 5; w.go(&five);
	Hold hd; hd.v.emplace_back(); hd.v.resize(3); printf("%d\n", (int)hd.v.size());
	Mg m; char c = 1; long l = 2; printf("%d %d %d\n", m.bat({l}, Bs<char>(&c), {}), m.bat(Vw<long>(&l, 1), Bs<char>(c), {}), m.bat({l, l}, {}, {}));
	std::vector<const char*> v(3, {}); std::vector<int> q(2, {}), q1(2, {5}); std::vector<double> dq(2, {1.5}); printf("%d %d %d %g %d\n", (int)v.size(), v[2] == nullptr, q[1] + q1[1], dq[1], (int)q.size());
}
