#include "shapes.h"
#include <cstdio>
int first();
namespace Shapes {
typedef Vec<double> Vecd;
}
int main() {
	Shapes::Vecd v{3, 4};
	std::printf("%d %g %d %d %d %d\n", first(), v.sum(), Shapes::Plain().v, Shapes::twice(6), int(Shapes::Color::Red),
		Shapes::Two<char>{1, 9}.u);
}
