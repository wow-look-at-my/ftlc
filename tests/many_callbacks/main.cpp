// Each caller passes one known function out of very many: its copy of the dispatcher loses all other cases at one time.
#include <cstdio>
using F = float (*)(float);
float total;
volatile int pick = 77;
template <int N> static float f(float x) {
	if (N % 3 == 0) total += x;
	if (N % 5 == 0 && x > 2) return x * N;
	return x + N;
}
static float apply(F p, float x) {
	if (x > 1e9f) return total;
	return p(x) * 2;
}
#define ROW(M, n) M(n) M(n + 1) M(n + 2) M(n + 3) M(n + 4) M(n + 5) M(n + 6) M(n + 7)
#define PAGE(M, n) ROW(M, n) ROW(M, n + 8) ROW(M, n + 16) ROW(M, n + 24) ROW(M, n + 32) ROW(M, n + 40) ROW(M, n + 48) ROW(M, n + 56)
#define ALL(M) PAGE(M, 0) PAGE(M, 64) PAGE(M, 128) PAGE(M, 192) PAGE(M, 256) PAGE(M, 320)
#define ENTRY(n) f<n>,
static F table[] = {ALL(ENTRY)};
template <int N> [[gnu::noinline]] static float g(float x) { return apply(f<N * 7 % 384>, x) + apply(f<N * 11 % 384>, x + 1); }
#define CALL(n) sum += g<n>((n) % 9);
int main() {
	float sum = apply(table[pick], 3);
	PAGE(CALL, 0)
	std::printf("%.1f %.1f %zu\n", sum, total, sizeof(table) / sizeof(*table));
}
