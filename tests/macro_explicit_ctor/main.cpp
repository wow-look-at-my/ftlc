#include "str.h"
#include <cstdio>
int from_lib();
int from_user();
int main() {
	int a = from_lib(), b = from_user(), c = lib::Pick::of("x") * 10 + lib::size_of(7);
	printf("%d %d %d %d\n", a, b, c, lib::Str::made);
}
