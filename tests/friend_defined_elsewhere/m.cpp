#include "p.h"
namespace ue { int a(); int b(); int c(); int d() { return hash(1) + hash(P{}); } }
int main() { printf("%d %d %d %d\n", ue::a(), ue::b(), ue::c(), ue::d()); }
