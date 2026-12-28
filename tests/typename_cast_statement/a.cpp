extern "C" int printf(const char*, ...); struct D { int v; static constexpr int C = 0; struct P { int id; P(int i) : id(i) {} P() : id(0) {} void to(int& o) { o += id; } int g; }; using Q = P; };
template <class T> struct TT { using U = typename T::P; };
struct E : D { static int f(const int id) { int r = 1; if constexpr (E::C > 0) { typename E::P(id).to(r); return r; } else { return 3; } } static int h(const int id) { int r = 1; typename E::P(id).to(r); typename E::Q(id).to(r); typename TT<D>::U(id).to(r); typename E::P(x); x.id = 5; typename E::P(id + 1).to(r); return r + x.id; } };
template <class T> int k(const int id) { int r = 0; typename T::P(id).to(r); typename T::Q(id).to(r); return r; }
int main() { printf("%d %d %d\n", E::f(2), E::h(7), k<D>(3)); }
