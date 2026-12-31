#define OTHER 1
#include <cstdio>

#include "derived.h"

int number(Base& b);
Ref<Late> Derived::make() { return Base::make(); }
int main() {
	Derived d;
	std::printf("%d\n", number(d));
}
