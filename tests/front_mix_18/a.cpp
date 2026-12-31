// a.cpp holds Rq.

#include <cstdio>
#include <initializer_list>
#include <type_traits>
#include <string>
// `T(*p->f());` and `T(*x);`
struct Rq { const char* u; const char* get() const { return u; } }; int seen = 0;
struct Ev { Ev(const char* s) { seen += s[0]; } Ev(char c) { seen += c; } };
void ev(Rq* const& q) { Rq* const* pq = &q; Ev(*(*pq)->get()); Ev((*pq)->get()); }
struct Ptr2 { Rq* r; Rq* operator->() const { return r; } Rq& operator*() const { return *r; } }; struct Us { const char* c; const char* operator*() const { return c; } }; struct Rq2 { Us get() const { return {"z"}; } };
void ev2(Rq2* q) { Ev(*q->get()); }
// inherited assignment from the base
struct Bt { float w = 0; Bt& operator=(const Bt&) = default; Bt() = default; Bt(float w) : w(w) {} };
struct Dt : Bt { using Bt::operator=; }; struct Bg { float w = 0; }; struct Dg : Bg { using Bg::operator=; };
template <class T> float fill(float v) { T t{}; if constexpr (std::is_base_of_v<Bt, T>) t = Bt{v}; else t = Bg{v}; return t.w; }
// a view of an initializer list, constrained constructor
template <class T> concept Cst = std::is_const_v<T>;
template <class T> struct Vw { T* p; int n; constexpr Vw() : p(nullptr), n(0) {} constexpr Vw(T* p, int n) : p(p), n(n) {}
	template <class O> requires (sizeof(O) > 200) constexpr Vw(O&& o) : p(o.p), n(o.n) {}
	constexpr Vw(std::initializer_list<std::remove_const_t<T>> l) requires Cst<T> : p(l.begin()), n((int)l.size()) {} };
enum class A1 : unsigned char { X, Y = 5, Z };
int cnt(Vw<const A1> v) { int s = 0; for (int i = 0; i < v.n; ++i) s = s * 10 + (int)v.p[i]; return s; }
template <class U> int tcnt(U) { return cnt(Vw<const A1>({ A1::Y, A1::Z, A1::X })) + cnt({ A1::Y }); }
template <class T> using CV = Vw<const T>; int cv() { return cnt(CV<A1>({ A1::Z, A1::Y })); }
int main() {
	Rq r{"abc"}; ev(&r); printf("%d\n", seen); Rq2 r2; ev2(&r2); printf("%d\n", seen);
	printf("%g %g\n", fill<Dt>(3), fill<Dg>(4));
	printf("%d %d\n", tcnt(1), cv());
}
