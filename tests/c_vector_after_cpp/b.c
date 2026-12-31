#include <string.h>
int f(void) {
	typedef unsigned short v82 __attribute__((vector_size(16)));
	v82 a = {1, 2}, b = {2, 1};
	v82 c = a + b;
	return c[0];
}
