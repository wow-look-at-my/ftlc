#include "line.h"
long line() {
	Shape::Line<long> l{{1, 2}, {3, 4}};
	return l.from.y + l.to.y;
}
