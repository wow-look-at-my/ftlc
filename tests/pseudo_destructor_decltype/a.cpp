#include <new>
extern "C" int printf(const char*, ...); struct F { int v; ~F() { printf("~%d ", v); } }; struct V { virtual ~V() { printf("V "); } }; struct W : V { ~W() { printf("W "); } };
struct T { F m; int g; static void d(void* p) { static_cast<decltype(m)*>(p)->~decltype(m)(); [](void* q) { ((decltype(g)*)q)->~decltype(g)(); ((decltype(m)*)q)->~decltype(m)(); }(p); } };
int main() { alignas(8) char b[16]; new (b) F{4}; T::d(b); new (b) W; V* v = (V*)b; v->~decltype(V())(); F* f = new (b) F{6}; f->~decltype(F{9})(); f->F::~F(); printf("\n"); }
