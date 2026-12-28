#define MORE 6
#include "make.h"
struct Six : Base { int k; Six(int k, long l) : k(k + int(l)) {} int get() const override { return k + more(); } static Base* create(int k) { return make<Six>(k, 1L); } };
int all(int k);
Base* extra(int k);
int b(int k) { Node<Six> n; Base* p = n.create(k); int r = p->get() + all(k) * 100; delete p; return r + extra(k)->get() + extra(0)->get(); }
