#include "h.h"

int main() {
	Box<Num> x(Num(3));
	printf("%d\n", a());
	printf("%d\n", b());
	printf("%d %d %d\n", x.late(), int(x.get(5)), x.gone(nullptr) == nullptr);
}

template <class T> typename T::missing* Box<T>::gone(typename T::missing* p) { return p; }
