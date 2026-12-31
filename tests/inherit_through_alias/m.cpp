#include <cstdio>
struct Name { int v; };
struct Set { int s; };
struct Op { virtual ~Op() {} virtual int run() = 0; };
template <class T> struct ValueOp : Op { T t; ValueOp(const Name& n, const Set& s, int k) : t(n.v + s.s + k) {} explicit ValueOp(const Name& n, const T& v) : t(v) {} int run() override { return int(t); } };
template <class T, bool B> struct Pick { using type = ValueOp<T>; };
template <class T> using In = typename Pick<T, true>::type;
template <class T, class... A> T* make(A&&... a) { return new T(static_cast<A&&>(a)...); }
template <class T> struct Factory {
	class Lit : public In<T> { public: using In<T>::In; int run() override { return 100 + In<T>::run(); } };
	Op* create(const Set& s) { static const Name n{5}; return make<Lit>(n, s, 3); }
};
template <class T> struct Own : In<T> { using In<T>::In; };
int main() { Set s{2}; Op* a = Factory<int>().create(s); Op* b = Factory<float>().create(s); Own<int> c(Name{1}, s, 4); std::printf("%d %d %d\n", a->run(), b->run(), c.run()); }
