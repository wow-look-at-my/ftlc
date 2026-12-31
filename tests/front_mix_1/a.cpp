#include <cstdio>
template <class T> struct Stat { T v; };
template <> class Stat<float> {
public:
	Stat<float>(int a, float b) : x(a), y(b) {}
	~Stat<float>() { printf("gone %d\n", x); }
	int x; float y;
};
int main() {
	Stat<float> s(3, 2.5f);
	printf("%d %g\n", s.x, s.y);
}
