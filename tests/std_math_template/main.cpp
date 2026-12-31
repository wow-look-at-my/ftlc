// A program adds math functions for its own classes to std. Calls with numbers still use the library.
#include <cmath>
#include <cstdio>
template <class T> struct Num { T v; operator double() const { return v; } };
struct Half { float v; explicit operator float() const { return v; } };
namespace std {
template <class T> inline Num<T> sqrt(Num<T> const &x) { return {T(std::sqrt((double)x))}; }
template <class T> inline Num<T> pow(Num<T> const &x, Num<T> const &y) { return {T(std::pow((double)x, (double)y))}; }
template <class T> inline Num<T> abs(Num<T> const &x) { return {T(std::abs((double)x))}; }
template <class T> inline Num<T> floor(Num<T> const &x) { return {T(std::floor((double)x))}; }
template <class T> inline Num<T> sin(Num<T> const &x) { return {T(std::sin((double)x))}; }
inline Half sqrt(Half x) { return {std::sqrt((float)x)}; }
inline Half sin(Half x) { return {std::sin((float)x)}; }
}
template <class T> T later(int n) { return T(sqrt(5) + sqrt(n)); }
int main() {
	std::printf("%g %g %g\n", 1.0 + sqrt(16), sqrt(2.25f), sqrt(9.0));
	std::printf("%g %g %g\n", std::sqrt(16), std::sqrt(2.25f), std::sqrt(9.0));
	std::printf("%g %g %g %g\n", floor(3), sin(0), std::floor(3), std::sin(0));
	std::printf("%g %d %g\n", pow(2, 3), abs(-3), std::pow(2, 3));
	std::printf("%g %g\n", sqrt(Num<double>{4}).v, later<double>(4));
}
