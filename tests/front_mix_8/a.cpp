// a.cpp holds P.

#include <cstdio>
#include <type_traits>
#include <utility>
// inherited constructors named through a leading `::`
namespace P { template <class T, class R> struct MA { T v; int o; template <class W> MA(W& w, const T& x) : v(x), o(w.id) {} template <class W> explicit MA(W& w) : v(), o(w.id + 1) {}
	template <class W> MA(W& w, const int& a, float) = delete; int plain() const { return 1; } }; }
struct NoR {}; template <int N> struct RR {};
template <class T, int N = 0> struct Attr : public ::P::MA<T, typename std::conditional<N == 0, NoR, RR<N>>::type> {
	using ::P::MA<T, typename std::conditional<N == 0, NoR, RR<N>>::type>::MA;
	using ::P::MA<T, typename std::conditional<N == 0, NoR, RR<N>>::type>::plain;
};
template <int N> struct Attr<char, N> : public ::P::MA<char, NoR> { using ::P::MA<char, NoR>::MA; };
struct Wid { int id = 4; template <class T, int N = 0> struct TA : Attr<T, N> { using Attr<T, N>::Attr; }; };
struct Row : Wid {
	enum E { A = 2 };
	Attr<E> a; Attr<int, 3> b; Attr<char> c; TA<short> d;
	Row() : a(*this, E::A), b(*this), c(*this, 'x'), d(*this, 9) {}
};
// calls of an explicit member template whose name also has an ordinary overload in a template
template <class T> struct Dlg {
	template <class U> int Proc(void* p) const { return *(int*)p + (int)sizeof(U); }
	template <class U> [[deprecated("x")]] int Old(void* p) const { return Proc<U>(p); }
};
template <class R, class... A> struct Wrap {
	template <class D, int... I> static R impl(const D& d, std::integer_sequence<int, I...>, A... a) { int x = (0 + ... + a); return d.template Proc<char>(&x); }
};
void ff(void*) {}
template <auto F> struct Q { static constexpr bool p = std::is_same_v<decltype(F), void (*)(void*)>; static constexpr bool q = std::is_same_v<decltype((F)), void (*)(void*)>; };
template <void (&F)(void*)> struct Qr { static constexpr bool p = std::is_same_v<decltype(F), void (&)(void*)>; };
int main() {
	Row r; printf("%d %d %d %d %c %d %d\n", r.a.v, r.a.o, r.b.v, r.b.o, r.c.v, r.d.v, r.a.plain());
	Dlg<int> d; printf("%d\n", Wrap<int, int, int>::impl(d, std::integer_sequence<int, 0, 1>(), 3, 4));
	printf("%d %d %d\n", Q<ff>::p, Q<&ff>::q, Qr<ff>::p);
}
