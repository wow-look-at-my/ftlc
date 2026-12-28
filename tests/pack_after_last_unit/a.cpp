#include "make.h"
template <int N> struct Writer : Base {
	int v;
	Writer(int a, long b, char c) : v(a + int(b) + c) {}
	static Base* create(int k);
	int get() const override;
};
template <int N> static int run_node(int k) { Node<Writer<N>> n; Base* b = n.create(k); int r = b->get(); delete b; return r; }
static Entry one(run_node<1>), two(run_node<2>);
template <int N> struct Extra : Base { int get() const override { struct Two { int a, b; }; Two* t = make<Two>(N, 7); int r = t->a * t->b; delete t; return r; } };
Base* extra(int k) { static Extra<3> e; static Extra<4> f; return k ? (Base*)&e : &f; }
template <int N> Base* Writer<N>::create(int k) { return make<Writer>(k, 10L, char(N)); }
template <int N> int Writer<N>::get() const { int* p = make<int>(v * N); int r = *p; delete p; return r; }
int all(int k) { int r = 0; for (Entry* e = Entry::all; e; e = e->next) r = r * 1000 + e->run(k); return r; }
