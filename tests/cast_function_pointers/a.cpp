#include "f.h"
enum Level : unsigned char { Low = 7 };
struct Node { int v; };
static int last;
static int add_int(int a, int b) { return a + b; }
static long add_long(long a, long b) { return a + b * 2; }
static bool is_node(Node *n, int v) { return n->v == v; }
static signed char negative(int a, int) { return (signed char)-a; }
static Level level(int, int) { return Low; }
static double half(double d) { return d / 2; }
static float third(float f) { return f / 4; }
static void note(int *p) { last = *p; }
static int read_last() { return last; }
static unsigned top(unsigned a) { return a | 0x80000000u; }
static const char *name(const char *s, int k) { return s + k; }
any_fn pick(int k) {
    switch (k) {
        case 0: return (any_fn)add_int;
        case 1: return (any_fn)add_long;
        case 2: return (any_fn)is_node;
        case 3: return (any_fn)negative;
        case 4: return (any_fn)level;
        case 5: return (any_fn)half;
        case 6: return (any_fn)third;
        case 7: return (any_fn)note;
        case 8: return (any_fn)read_last;
        case 9: return (any_fn)top;
        default: return (any_fn)name;
    }
}
