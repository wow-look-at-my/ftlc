#include "meta.h"
#include "decl.h"
int a();
int b();
int main() { printf("%d %d %d\n", a(), b(), Use::early() + Use::late()); }
