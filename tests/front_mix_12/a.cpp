#include <cstdio>
#include <type_traits>
#include <utility>
// a pack of using-declarations merges constrained member templates of several bases
template <class T, unsigned I> struct PB { using M = std::remove_cv_t<std::remove_reference_t<T>>; M m;
	template <unsigned C> requires (I == C) void Out(const M& o) { if constexpr (std::is_reference_v<T> && !std::is_const_v<std::remove_reference_t<T>>) const_cast<M&>(o) = std::move(this->m); }
	int plain(char (*)[I + 1]) { return I; } };
template <class F, class S> struct Parms;
template <class... A, unsigned... I> struct Parms<void(A...), std::integer_sequence<unsigned, I...>> : PB<A, I>... {
	using PB<A, I>::Out...; using PB<A, I>::plain...;
	template <class... C> Parms(C&&... a) : PB<A, I>{ std::forward<C>(a) }... {}
};
template <class... A> struct Wrap { template <class D, unsigned... I> static void impl(const D& d, std::integer_sequence<unsigned, I...>, A... a) {
	Parms<void(A...), std::integer_sequence<unsigned, I...>> p((A&&)a...); d(p); (p.template Out<I>(a), ...); }
	template <class D> static void call(const D& d, A... a) { impl(d, std::make_integer_sequence<unsigned, sizeof...(A)>{}, a...); } };
// only one user conversion takes part in matching the arms of ?:
namespace EL { enum Type : int { A, B, Num }; }
template <class E> struct ByteE { ByteE() = default; ByteE(E v) : v((unsigned char)v) {} explicit ByteE(int v) : v(v) {} operator E() const { return (E)v; } unsigned char v; };
struct SL { SL(const EL::Type t) : f(t) {} SL(const ByteE<EL::Type> t) : f(t) {} operator EL::Type() const { return f; } bool operator==(const EL::Type o) const { return o == f; } EL::Type f; };
struct Rs { ByteE<EL::Type> fl = EL::Num; const SL get() const { return fl == EL::Num ? SL(EL::A) : fl; } };
// a deleted member operator== against a defaulted friend
struct Hd { bool null() const { return i == ~0u; } protected: Hd() {} Hd(unsigned i) : i(i) {} friend bool operator==(const Hd&, const Hd&) = default; unsigned i = ~0u; };
struct Gh : Hd { Gh() {} explicit Gh(unsigned i) : Hd(i) {} bool operator==(int h) const { return i == h; } friend bool operator==(const Gh&, const Gh&) = default; bool operator==(const Hd&) const = delete; };
struct Data { Gh g; }; struct Prox { Gh get() const { return Gh(4); } };
// an aggregate with designated members in a nested brace
struct Pfd { int fd; short ev, rv; };
template <class T> struct Loc { T t; static Loc make() { return Loc{ .t = T(3) }; } };
int main() {
	int a = 1; const char* s = "s";
	Wrap<int&, const char*, long>::call([](auto& p) { p.PB<int&, 0>::m = 42; char q[2]; printf("%d\n", p.plain(&q)); }, a, s, 5L); printf("%d %s\n", a, s);
	Rs r; printf("%d ", (int)r.get()); r.fl = EL::B; printf("%d\n", (int)r.get());
	Data d{Gh(4)}; Prox p; const Prox* pp = &p; const Data& cd = d; printf("%d %d %d\n", cd.g == pp->get(), cd.g != Gh(3), cd.g == 4);
	Pfd pf[1] = { {.fd = 7, .ev = 1} }; printf("%d %d %d\n", pf[0].fd, pf[0].ev, pf[0].rv); printf("%d\n", Loc<int>::make().t);
}
