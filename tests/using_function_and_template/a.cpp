#define VV 3
extern "C" int printf(const char*, ...);
struct S1 {}; struct S2 {}; struct S3 {};
#if VV & 1
int h(const S1&) { return 1; } template <class T> int h(const T*) { return 2; } int h(const S2&) { return 3; }
#else
template <class T> int h(const T*) { return 2; } int h(const S1&) { return 1; } int h(const S2&) { return 3; } template <class T, class U> int h(const T*, U) { return 9; }
#endif
namespace N { struct K { S1 a; S2 b; }; 
#if VV & 2
struct Q {}; inline int h(const Q&) { return 4; }
#endif
using ::h; inline int h(const K& k) { return h(k.a) * 100 + h(k.b) * 10 + h(&k.a); } struct K2 { K k; }; inline int h(const K2& k) { return h(k.k) + 1000; } template <class T> int h(const T&, int) { return 7; } }
struct G { S1 a; friend int h(const G& g) { return h(g.a) + 50; } }; int h(const G*, int, int) { return 77; }
int main() { G g; printf("%d %d %d ", h(g), h(&g, 1, 2), h(&g)); N::K2 k; printf("%d %d %d\n", h(k), N::h(k.k.a), h(k, 1)); }
