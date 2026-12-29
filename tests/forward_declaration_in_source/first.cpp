// The declarations before the header do not make its names local to this file.
namespace Shapes {
template <class T>
class Vec;
class Plain;
template <class T>
T twice(T v);
enum class Color : int;
template <class A, class B>
struct Two;
}
#include "shapes.h"
int first() { return int(Shapes::Vecf{1, 2}.sum()) + Shapes::Plain().v + Shapes::twice(5) + Shapes::Two<int>{1, 2}.u; }
