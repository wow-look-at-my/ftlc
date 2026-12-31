#include "inner1.inl"
#include "inner2.inl"
int other(); int third();
int main() { printf("%d %d %d %d\n", phase(), app(), other(), third()); }
