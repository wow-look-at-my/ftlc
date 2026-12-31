// a.cpp holds M.

#include <cstdio>
// a class template specialisation whose base has the same name in another namespace
namespace M { template <class T> struct Vc { T X, Y; Vc() = default; Vc(T x, T y) : X(x), Y(y) {} explicit Vc(T x) : X(x), Y(x) {} static T Dot(const Vc& a, const Vc& b) { return a.X * b.X + a.Y * b.Y; } }; }
namespace C {
using R = float;
template <class T, int d> class Vc { public: static const int NumElements = d; using FE = T; T v[d]; T& operator[](int i) { return V[i]; } private: FE V[NumElements]; };
template <> class Vc<R, 2> : public M::Vc<R> {
public:
	using M::Vc<R>::X; using M::Vc<R>::Y;
	Vc() = default;
	explicit Vc(const R x) : M::Vc<R>(x, x) {}
	Vc(const R x, const R y) : M::Vc<R>(x, y) {}
	Vc(const M::Vc<R>& o) : M::Vc<R>((M::Vc<R>)o) {}
	Vc<R, 2> operator*(const R o) const { return Vc<R, 2>(X * o, Y * o); }
	Vc<R, 2> operator+(const Vc& o) const { return Vc(X + o.X, Y + o.Y); }
	static inline R Dot(const Vc<R, 2>& a, const Vc<R, 2>& b) { return M::Vc<R>::Dot(a, b); }
	template <class U> Vc<R, 2> tm(U u) const { return Vc<R, 2>(X + u, Y + u); }
};
template <class T> struct Seg { Vc<T, 2> p, a; T l; Vc<T, 2> x2() const { return p + a * l; } Seg(const Vc<T, 2>& p, const Vc<T, 2>& a) : p(p), a(a), l(2) {} };
struct Tr { Seg<R> s; Tr(const Vc<R, 2>& a, const Vc<R, 2>& b) : s(a, b) {} Vc<R, 2> x2() const { return s.x2(); } };
}
// a field declared later in a nested class hides an enumerator of the enclosing class
struct Ctx {
	enum Op { Poll, Count };
	struct Val { void add(const Val& o) { t += o.t; Count += o.Count; } long t = 0; unsigned Count = 0; };
	Val v[Count];
};
int main() {
	C::Tr t({1, 2}, {3, 4}); auto x = t.x2(); printf("%g %g %g %g\n", x.X, x.Y, C::Vc<float, 2>::Dot(x, x), x.tm(2).Y);
	C::Vc<double, 4> q; q[3] = 4; printf("%g %d\n", q[3], (int)sizeof q);
	Ctx::Val a, b; b.Count = 4; a.add(b); a.add(b); printf("%u\n", a.Count);
}
