#include <cstdio>
#include <utility>
#include <tuple>
// pointer to member of a const-qualified class argument
template <bool C, class K, class F> struct MemFn;
template <class K, class R, class... A> struct MemFn<false, K, R(A...)> { typedef R (K::*Type)(A...); };
template <class K, class R, class... A> struct MemFn<true, K, R(A...)> { typedef R (K::*Type)(A...) const; };
template <class T> struct Ref { T* p; };
template <class T> struct Ptr { T* p; Ptr(const Ref<T>& r) : p(r.p) {} template <class U> Ptr(const Ref<U>& r) : p(r.p) {} };
template <bool C, class K, class F, class... V> struct Inst;
template <bool C, class K, class R, class... A, class... V> struct Inst<C, K, R(A...), V...> {
	using M = typename MemFn<C, K, R(A..., V...)>::Type;
	Ptr<K> o; M m; std::tuple<V...> v;
	template <class... I> explicit Inst(const Ptr<K>& o, M m, I&&... i) : o(o), m(m), v(std::forward<I>(i)...) {}
	R call(A... a) const { return std::apply([&](auto... x) { return (o.p->*m)(a..., x...); }, v); }
};
struct W {
	int k = 5;
	double get(int a) const { return k + a; }
	double get2(int a, float f) const { return k + a + f; }
	double set(int a) { return k = a; }
};
template <class U, class... V>
double bind(const U* u, typename MemFn<true, U, double(int, std::decay_t<V>...)>::Type f, V&&... v) {
	Inst<true, const U, double(int), std::decay_t<V>...> i(Ref<const U>{u}, f, std::forward<V>(v)...);
	return i.call(10);
}
template <class U> double bind(U* u, typename MemFn<false, U, double(int)>::Type f) {
	Inst<false, U, double(int)> i(Ref<U>{u}, f);
	return i.call(20);
}
// decltype of an `auto` template parameter that is a function pointer
void ff(void*) { printf("ff\n"); }
bool gg(void*, const void*, int x) { return x > 2; }
template <class T> void del(void*) { printf("del %d\n", (int)sizeof(T)); }
struct Hd { int a; };
template <auto... F> struct Table : Hd { std::tuple<decltype(F)...> fs; };
template <> struct Table<> : Hd {};
template <class T, auto... F> inline constexpr const Table<F...> TableV = {{7}, std::make_tuple(F...)};
template <class T, auto... F> const Hd* pick() { return &TableV<T, F...>; }
template <class T> const Table<&del<T>, &gg>* two() { return (const Table<&del<T>, &gg>*)pick<T, &del<T>, &gg>(); }
// object pointer against bool, integer and base-pointer overloads
struct Obj { virtual ~Obj() {} }; struct Cls : Obj {}; struct Blend : Obj {};
template <class T> struct ObjP { T* t; T* Get() const { return t; } operator T*() const { return t; } explicit operator bool() const { return t; } };
void out(const char*, bool) { printf("bool\n"); }
void out(const char*, int) { printf("int\n"); }
void out(const char*, float) { printf("float\n"); }
void out(const char*, const wchar_t*) { printf("wchar\n"); }
void out(const char*, const Cls*) { printf("cls\n"); }
void out(const char*, const Obj*) { printf("obj\n"); }
struct Seq { ObjP<Blend> s; };
int main(int c, char**) {
	W w;
	printf("%g\n", bind(&w, &W::get));
	printf("%g\n", bind((const W*)&w, &W::get2, 0.5f));
	printf("%g\n", bind(&w, &W::set));
	auto* t = two<long>(); std::get<0>(t->fs)(nullptr); printf("%d %d\n", t->a, std::get<1>(t->fs)(nullptr, nullptr, 3));
	printf("%d\n", pick<int, &gg>()->a);
	Blend b; ObjP<Blend> p{&b}; Seq s{{&b}}; Seq* sp = &s;
	out("a", p); out("a", &b); out("a", c ? sp->s : nullptr); out("a", c > 5);
}
