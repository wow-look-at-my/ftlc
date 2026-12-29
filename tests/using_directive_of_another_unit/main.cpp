#include "shape.h"
#include <cstdio>
int physics();
float other();
double root(double x) { return x * 2; }
int main() {
	std::printf("%d %g %g\n", physics(), other(), Tool::length(Math::Vector<double>{1, 2}));
}
