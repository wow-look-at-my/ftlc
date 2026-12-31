#ifndef SHAPES_H
#define SHAPES_H
namespace Shapes {
template <class T>
class Vec {
public:
	T x, y;
	T sum() const { return x + y; }
};
class Plain {
public:
	int v = 4;
};
template <class T>
T twice(T v) { return v + v; }
enum class Color : int { Red = 7 };
typedef Vec<float> Vecf;
template <class T, class U = int>
struct Two { T t; U u; };
}
#endif
