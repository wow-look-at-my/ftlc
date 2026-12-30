// a.cpp holds Fast.

#include <cstdio>
#include <emmintrin.h>
// overloaded function template name as argument deduced to one specialisation
struct Fast {}; struct Num {};
typedef __m128 P4; typedef __m128d P2;
template <class P> inline P pmin(const P& a, const P& b) { return a < b ? a : b; }
template <> inline P4 pmin<P4>(const P4& a, const P4& b) { return _mm_min_ps(a, b); }
template <> inline P2 pmin<P2>(const P2& a, const P2& b) { return _mm_min_pd(a, b); }
template <int M, class P> inline P pmin(const P& a, const P& b) { return pmin<P>(a, b); }
template <class P, class Op> inline P prop(const P& a, const P& b, Op op) { return op(a, b); }
template <> inline P4 pmin<3, P4>(const P4& a, const P4& b) { return prop(a, b, pmin<P4>); }
template <> inline P2 pmin<3, P2>(const P2& a, const P2& b) { return prop(a, b, pmin<P2>); }
int main() {
	P4 r = pmin<3>(_mm_set1_ps(2), _mm_set1_ps(3));
	P2 q = pmin<3>(_mm_set1_pd(5), _mm_set1_pd(3));
	printf("%g %g\n", _mm_cvtss_f32(r), _mm_cvtsd_f64(q));
}
