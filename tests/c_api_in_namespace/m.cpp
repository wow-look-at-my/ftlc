#define MUL 7
#include "api.h"
extern "C" int printf(const char*, ...);
extern "C" int c2(void);
struct state { char c; };
static int helper(int x) { return x * 100; }
enum { LOCAL = 9 };
typedef char num;
int x();
int main() { z_t z = {3, 0}; printf("%d %d %d %d %d %d\n", api_run(&z, M_B, [](z_t* q, mode m) { return q->a * 10 + m; }), c2(), helper(1), api_tab[3] + LOCAL, (int)sizeof(num) + (int)sizeof(state), api_inl(&z)); printf("%d\n", x()); }
