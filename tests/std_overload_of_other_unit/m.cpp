#include <cmath>
#include <math.h>
extern "C" int printf(const char*, ...);
float a();
template <unsigned N> unsigned prev(unsigned k, float f) { return k == N ? f - 1 : floor(f); }
template <class T> T root(T f) { return sqrt(f) + std::floor(f); }
struct Keep { static float cut(float f) { return floor(f) + std::sqrt(f); } };
int main() { printf("%g %u %u %g %g\n", a(), prev<3>(2, 6.75f), prev<3>(3, 6.75f), root(16.5f), Keep::cut(4.0f)); }
