#pragma once
#include "math.h"
#include "physics.h"
double root(double x);
namespace Shape {
using namespace Math;
}
namespace Tool {
using namespace Shape;
template <class R>
R length(const Vector<R> &a) {
	Vector<R> b = a;
	return R(root(3)) + b.x + b.y;
}
}
