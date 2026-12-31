#define STR2(x) #x
#define STR(x) STR2(x)
#define JOIN(a, b) a.b
#include STR(JOIN(w, h))
int main() { return X; }
