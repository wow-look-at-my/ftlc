#define FORCEINLINE inline
#define LOCTEXT_LEN 2
#include "mod.h"
#define LOCTEXT "main"
int GCount = 0;
static const char* Table[] = {
#define ITEM(n) #n,
TYPE_LIST(ITEM)
#undef ITEM
};
int Add(int A, int B) { return A + B; }
int A(); int B();
int PIx() { return pi(); }
int main() { ++GCount; printf("%s %s %d %d %d\n", Table[Type_Bar], LOCTEXT, Add(1), ModSize(), (int)TTraits<FName>::V); int a = A(); int b = B(); printf("%d %d %d\n", a, b, GCount); }
