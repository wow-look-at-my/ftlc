// ge_b40.cpp holds Bound.

extern "C" int printf(const char*, ...);
// Vexing parse: a parenthesised initialiser of qualified calls is a variable.
template <class T> struct Bound { int v; static Bound Incl(const T& a) { return {int(a)}; } template <class U> static Bound Make(U a) { return {int(a) + 1}; } };
template <class T> struct Rng { typedef Bound<T> BT; int a, b; Rng(BT x, BT y) : a(x.v), b(y.v) {} explicit Rng(BT x) : a(x.v), b(0) {} };
typedef Rng<int> R; namespace NN { struct S { using BT = Bound<int>; }; }
struct DR : Rng<int> { DR(BT x, BT y) : Rng<int>(x, y) {} };
int run(int lo) {
	const int hi = 9;
	R r(R::BT::Incl(lo), R::BT::Incl(hi));
	R r2(R::BT::Incl(lo)); R r3(NN::S::BT::Incl(hi)); R r4(R::BT::Make<int>(lo), R::BT{4});
	R r5(R::BT::Incl(lo + 1));
	DR d(DR::BT::Incl(lo), DR::BT::Incl(hi)); if (d.b != 9) return 0; DR fn(DR::BT x, DR::BT y);
	return r.a * 1000 + r.b * 100 + r2.a * 10 + r3.a + r4.a * 10000 + r5.a * 100000;
}
int main() { printf("%d\n", run(3)); }
