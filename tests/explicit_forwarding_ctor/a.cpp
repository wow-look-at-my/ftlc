extern "C" int printf(const char*, ...);
struct Tag { int k; };
template <class T> struct Only { static_assert(sizeof(T) == 0 || !__is_same(T, T), "bad"); }; template <> struct Only<int> {}; template <> struct Only<const int> {};
template <class T> struct NoRef { using type = T; }; template <class T> struct NoRef<T&> { using type = T; };
class V { public: V() {} explicit V(const Tag& t) : k(t.k) {} template <class T> explicit V(T&& v) : k((Only<typename NoRef<T>::type>(), v)) {} int k = -1; };
struct Bs { virtual V find(int n) const { return V(n); } virtual ~Bs() {} };
struct Dr : Bs { Bs* o = nullptr; V find(int n) const override { V r = Bs::find(n); if (r.k > 3) return r; if (o) { r = o->find(n + 10); } return r; } };
V sel(bool b, int n) { if (V r = V(n); r.k > 2) { return r; } else { V q; return b ? r : q; } }
V arr(int i) { V a[2]; a[1] = V(5); V& x = a[i]; const V& y = a[1]; V z = x; V w = y; z = w; return x; }
struct Hold { V v; int j; }; Hold mk() { V v(4); return {v, 1}; } void take(V v) { printf("%d ", v.k); }
V cd3(bool b) { V l(8); return b ? l : V(1); } V cond(bool b) { static V s(9); V l(8); return b ? s : l; }
int main() { Dr d, e; d.o = &e; printf("%d %d %d %d %d %d\n", d.find(1).k, d.find(5).k, sel(true, 1).k, sel(true, 6).k, arr(1).k, mk().v.k); V v(3); take(v); take(V(2)); Hold h{v, 2}; Hold h2 = h; printf("%d %d %d\n", h2.v.k, cond(true).k + cd3(true).k * 10, cond(false).k); }
