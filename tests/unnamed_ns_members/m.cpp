#define VAL 1
#include "h.h"
namespace oo { namespace { int mine = 7; int own() { return ++mine; } struct L { int a; }; } }
int a(); int b();
int main() { printf("%d ", P().g()); printf("%d %d %d ", oo::hf(), oo::own(), (int)sizeof(oo::L)); printf("%d ", a()); printf("%d\n", b()); }
