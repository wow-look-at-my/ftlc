#include <complex.h>
#include <fenv.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct S1 { char c; double d; short s; };
struct S2 { float x, y; };
struct S3 { long a, b, c; };
struct S4 { int a; float f; };
struct BF { unsigned a : 3; int b : 5; unsigned long long c : 40; unsigned d : 1; };
union U { float f; uint32_t u; unsigned char b[4]; };

__attribute__((noinline)) struct S2 mk2(float x) { return (struct S2){x, x * 2}; }
__attribute__((noinline)) struct S3 mk3(long x) { return (struct S3){x, x + 1, x + 2}; }
__attribute__((noinline)) struct S4 mk4(struct S4 s, struct S2 t, struct S3 u, double d, int i) { return (struct S4){s.a + (int)u.c + i, s.f + t.y + (float)d}; }
__attribute__((noinline)) double vsum(int n, ...) {
	va_list ap, ap2;
	va_start(ap, n);
	va_copy(ap2, ap);
	double s = 0;
	for (int i = 0; i < n; i++) {
		switch (i % 4) {
		case 0: s += va_arg(ap, int); break;
		case 1: s += va_arg(ap, double); break;
		case 2: s += va_arg(ap, long long); break;
		case 3: s += va_arg(ap, struct S2).y; break;
		}
	}
	va_end(ap);
	s += va_arg(ap2, int) * 1000;
	va_end(ap2);
	return s;
}
static jmp_buf jb;
__attribute__((noinline)) void jumper(int n) { if (n == 0) longjmp(jb, 42); jumper(n - 1); }
static volatile sig_atomic_t got;
static void on_sig(int s) { got = s; }
static int cmp_int(const void* a, const void* b) { return (*(const int*)a > *(const int*)b) - (*(const int*)a < *(const int*)b); }
typedef int (*binop)(int, int);
static int add(int a, int b) { return a + b; }
static int mul(int a, int b) { return a * b; }
static int sub(int a, int b) { return a - b; }
__attribute__((noinline)) int vla(int n) {
	int a[n];
	int (*m)[n] = malloc(sizeof(int[n][n]));
	for (int i = 0; i < n; i++) { a[i] = i * i; for (int j = 0; j < n; j++) m[i][j] = i ^ j; }
	int s = (int)sizeof a;
	for (int i = 0; i < n; i++) s += a[i] + m[i][n - 1 - i];
	free(m);
	return s;
}
__attribute__((noinline)) int interp(const unsigned char* code) {
	static void* tbl[] = {&&op_push, &&op_add, &&op_mul, &&op_halt};
	int st[16], sp = 0;
	goto *tbl[*code++];
op_push: st[sp++] = *code++; goto *tbl[*code++];
op_add: sp--; st[sp - 1] += st[sp]; goto *tbl[*code++];
op_mul: sp--; st[sp - 1] *= st[sp]; goto *tbl[*code++];
op_halt: return st[sp - 1];
}

int main(void) {
	printf("%zu %zu %zu %zu %zu %zu\n", sizeof(struct S1), _Alignof(struct S1), sizeof(struct BF), sizeof(long double), sizeof(wchar_t), sizeof(max_align_t));
	struct S2 a = mk2(1.5f); struct S3 b = mk3(10); struct S4 c = mk4((struct S4){3, 0.5f}, a, b, 2.25, 7);
	printf("%g %g %ld %ld %ld %d %g\n", a.x, a.y, b.a, b.b, b.c, c.a, c.f);
	printf("%g\n", vsum(8, 1, 2.5, 3LL, (struct S2){0, 4.5f}, 5, 6.5, 7LL, (struct S2){0, 8.5f}));
	struct BF bf = {7, -16, 0xFFFFFFFFFFULL, 1};
	bf.a += 2; bf.b -= 1; bf.c += 1;
	printf("%u %d %llu %u\n", bf.a, bf.b, (unsigned long long)bf.c, bf.d);
	union U u = {.f = -0.0f};
	printf("%08x %d %d %d\n", u.u, signbit(u.f) != 0, u.f == 0.0f, isnan(NAN) && !(NAN == NAN) && (NAN != NAN));
	volatile int vi = INT_MAX, vz = 0;
	volatile unsigned vu = 1;
	printf("%d %d %u %d %d %lld\n", -7 / 2, -7 % 2, vu << 31, (int)(vu << 31) >> 31, vi >> 1, (long long)INT_MIN / -1LL);
	__int128 big = (__int128)UINT64_MAX * UINT64_MAX;
	unsigned __int128 ub = (unsigned __int128)1 << 100;
	printf("%llx %llx %llu\n", (unsigned long long)(big >> 64), (unsigned long long)big, (unsigned long long)(ub / 1000000007 % 1000000));
	long double ld = 1.0L / 3.0L;
	volatile double dz = 0.0, tiny = DBL_MIN;
	printf("%.20Lf %Lg %g %g %g %a\n", ld, powl(2.0L, 70.5L), 1.0 / dz, tiny / 4, fmod(-7.5, 2), 0.1);
	printf("%.17g %.17g %ld %ld %g\n", rint(2.5), nearbyint(-3.5), lround(2.5), lrint(2.5), copysign(3, -0.0));
	double complex z = cexp(I * 3.141592653589793) + csqrt(-4.0);
	printf("%.6f %.6f %.6f\n", creal(z), cimag(z), cabs(3.0 + 4.0 * I));
	int r = setjmp(jb);
	if (r == 0) jumper(5);
	signal(SIGUSR1, on_sig);
	raise(SIGUSR1);
	printf("%d %d\n", r, (int)got == SIGUSR1);
	int arr[] = {9, -3, 7, 0, 22, -15, 4, 4};
	qsort(arr, 8, sizeof(int), cmp_int);
	int key = 7, *hit = bsearch(&key, arr, 8, sizeof(int), cmp_int);
	binop ops[] = {add, mul, sub};
	int acc = 1;
	for (int i = 0; i < 9; i++) acc = ops[i % 3](acc, i + 2);
	printf("%d %d %ld %d %d %d\n", arr[0], arr[7], (long)(hit - arr), acc, ops[0] == add, ops[1] == ops[2]);
	printf("%d %d\n", vla(7), interp((const unsigned char[]){0, 6, 0, 7, 2, 0, 3, 1, 3}));
	atomic_int ai = 5;
	int expect = 5;
	_Bool ok = atomic_compare_exchange_strong(&ai, &expect, 9);
	int before = atomic_fetch_add(&ai, 3);
	printf("%d %d %d\n", ok, before, atomic_load(&ai));
	char buf[64];
	int n = snprintf(buf, sizeof buf, "%-8s|%08.3f|%+5d|%#o|%5.1e|%c|%%|%.*s", "ab", -3.14159, 42, 8, 12345.678, 'z', 3, "abcdef");
	printf("%d [%s] %ld %s %g %lu\n", n, buf, strtol("  -0x1fz", NULL, 16), strstr("haystack needle", "need"), strtod("1e-320", NULL), strtoul("18446744073709551615", NULL, 10));
	uint32_t x = 0x12345678;
	unsigned char* p = (unsigned char*)&x;
	float f;
	memcpy(&f, &x, 4);
	printf("%02x %d %d %d %d %a\n", p[0], __builtin_popcount(x), __builtin_clz(x), __builtin_ctzll((uint64_t)x << 20), __builtin_bswap32(x) == 0x78563412, f);
	return vz;
}
