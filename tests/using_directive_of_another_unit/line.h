#pragma once
#include "math.h"
#include "physics.h"
// shape.h has the same directive. A unit can read one of the headers or both.
namespace Shape {
using namespace Math;
template <class T>
struct Line { Vector<T> from, to; };
}
