// main.cpp holds Step.

#include <cstdio>

// The callbacks call each other through a pointer, and each is small enough
// to copy.
using Step = int (*)(int);
extern Step steps[4];

static int stop(int n) { return n; }
static int first(int n) { return steps[n & 3](n - 1); }
static int second(int n) { return steps[n & 3](n - 1) + 1; }
Step steps[4] = {stop, first, second, first};

int main(int argc, char**) {
	int sum = 0;
	for (int k = 0; k < 40; ++k) sum += steps[k & 3](k * argc);
	std::printf("%d\n", sum);
}
