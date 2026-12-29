#include "shape.h"
#include "line.h"
#include <cstdio>
int physics();
float other();
long line();
double root(double x) { return x * 2; }
int main() {
	std::printf("%d %g %g %ld\n", physics(), other(), Tool::length(Math::Vector<double>{1, 2}), line());
}
