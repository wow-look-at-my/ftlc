// a.cpp holds First.

#include <cstdio>
// an elaborated type inside a class body declares the class in the namespace
struct First { class Enc* e; struct Info* i; virtual class Res* make() { return nullptr; } class Enc* f(struct Par* p); };
class Enc { public: virtual ~Enc() {} int k = 3; };
class Enc2 : public Enc { public: int z = 4; };
struct Info { int q = 6; };
struct Res { int r = 8; };
struct Res2 : public Res {};
struct Par { int par = 9; };
int use(Info* i, Par* p) { return i->q + p->par; }
class Enc* First::f(Par* p) { e->k += p->par; return e; }
namespace N { struct B { class Inner* n; }; struct Inner { int v = 2; }; struct Inner2 : Inner {}; }
// a call of a constructor whose first argument looks like a function declarator
template <class T> struct In {};
struct Fp { int (*f)(int); Fp(In<int>, int (*g)(int)) : f(g) {} Fp(In<char>, int (*g)(int)) : f(g) {} };
template <class T> struct Wr { static int Ex(int a) { return a * (int)sizeof(T); } int v; Wr(int v) : v(v) {} };
struct Sch {
	template <class T> int Add(T*) {
		Fp Function(In<int>(), Wr<T>::Ex);
		return Function.f(3);
	}
	template <class T> int Add2(T*) { Fp Function(In<char>(), &Wr<T>::Ex); return Function.f(5); }
};
// `<` as an operator inside template arguments
template <int I, int N, class T> struct Help {
	static int go(T& t) {
		int r = t + I;
		if (I < N) r += Help < I + 1 < N ? I + 1 : 0, (I + 1 < N ? N : 0), T > ::go(t);
		return r;
	}
	static int go2(T& t) { constexpr int J = I + 1; return Help < J < N ? J : 0, J < N ? N : 0, T>::go(t); }
};
// explicit specialisation of a class template named again inside its own members
template <class T, int d> struct Vec {
	T v[d];
};
template <> struct Vec<float, 3> {
	float x, y, z; Vec(float x, float y, float z) : x(x), y(y), z(z) {}
	Vec<float, 3> operator-(const float o) const { return Vec<float, 3>(x - o, y - o, z - o); }
	Vec<int, 2> two() const { return Vec<int, 2>{{(int)x, (int)y}}; }
	template <class U> Vec<U, 3> as() const;
};
int main() {
	Info i; Par p; First f; Enc2 e; f.e = &e; printf("%d %d %d\n", use(&i, &p), f.f(&p)->k, f.make() == nullptr);
	N::Inner2 n; printf("%d %d\n", n.v, Res2().r);
	long l = 0; Sch s; printf("%d %d\n", s.Add(&l), s.Add2(&l));
	int t = 1; printf("%d %d\n", Help<0, 3, int>::go(t), Help<0, 3, int>::go2(t));
	Vec<float, 3> v(5, 6, 7); printf("%g %d\n", (v - 1).y, v.two().v[1]);
}
