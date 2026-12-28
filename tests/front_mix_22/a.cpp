#include <cstdio>
#define PM(n) _Pragma(PMI(push_macro(n)))
#define PO(n) _Pragma(PMI(pop_macro(n)))
#define PMI(x) #x
#ifndef TRUE
#define TRUE 1
#endif
#define FALSE 0
#define FN(x) (x + 5)
PM("TRUE")
#undef TRUE
PM("FALSE")
#undef FALSE
PM("FN")
#undef FN
enum E { TRUE = 7, FALSE = 9, FN = 3 };
int s = TRUE + FALSE + FN;
PO("TRUE")
PO("FALSE")
PO("FN")
int t = TRUE + FALSE * 100 + FN(1);
_Pragma("push_macro(\"TRUE\")")
#undef TRUE
#define TRUE 50
int u = TRUE;
_Pragma("pop_macro(\"TRUE\")") int v = TRUE;
int main() { printf("%d %d %d %d\n", s, t, u, v); }
