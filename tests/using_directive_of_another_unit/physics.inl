// The directive below is for this unit only.
#include "shape.h"
namespace Physics {
double root(double x) { return x + 100; }
float root(float x) { return x + 200; }
}
using namespace Physics;
int physics() { return int(Physics::root(1.0)) + int(sizeof(Physics::Vector<char, 3>)); }
