#include <cstdio>
int a();
int b();
extern int made[8], freed[8];
int main() {
	int x = a(), y = b();
	printf("%d %d |", x, y);
	for (int i = 0; i < 6; ++i) printf(" %d/%d", made[i], freed[i]);
	puts("");
}
