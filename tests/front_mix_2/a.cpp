#include <cstdio>
template <class K, class V> struct TPair { K k; V v; };
template <class... T> struct Var {
	template <class U> static constexpr int IndexOf() { int i = 0, r = -1; ((r = __is_same(U, T) && r < 0 ? i : r, ++i), ...); return r; }
	template <class U> const U& Get() const { return *(const U*)buf; }
	alignas(8) char buf[32];
};
struct Info {
	template <typename T> struct TPair {
		T* Dst; T* Src;
		TPair(T* Dst, T* Src) : Dst(Dst), Src(Src) {}
	};
	typedef TPair<int  > FI;
	typedef TPair<float> FF;
	typedef Var<FI, FF> S;
	enum class E : unsigned char { I = S::IndexOf<FI >(), F = S::IndexOf<FF>(), };
	FI const& Get() const { return s.Get<FI  >(); }
	S s;
};
// value-initialised empty member of a constant aggregate
struct Empty {};
struct Reg { int (*f)(int); const char* n; int* p; Empty e; };
int fn(int a) { return a * 2; }
int glob = 7;
struct St { static constexpr Reg R[] = { { fn, "fn", &glob, Empty() }, { fn, "g", &glob, Empty{} } }; };
struct Do { template <class... A> Do(A&&... a) { printf("%d\n", (int)sizeof...(a)); } };
static Do d{ "x", St::R, 2, nullptr, 0 };
typedef float V4 __attribute__((vector_size(16)));
constexpr V4 mk(float a, float b, float c, float d) { return V4{a, b, c, d}; }
struct Tri { constexpr static V4 Edges[2] = { mk(1, 0, 0, 0), mk(0, 2, 0, 0) }; };
int main() {
	int a = 1, b = 2;
	Info::FI p(&a, &b);
	printf("%d %d %d\n", *p.Dst, (int)Info::E::I, (int)Info::E::F);
	for (auto& r : St::R) printf("%s %d %d\n", r.n, r.f(4), *r.p);
	printf("%g %g\n", Tri::Edges[0][0], Tri::Edges[1][1]);
}
