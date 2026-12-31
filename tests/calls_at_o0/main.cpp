#include <cstdio>

int state = 7;
int step(int x) { return state = state * 5 + x; }
void mix(int x) { state ^= x; }
int run(int c, int d) {
	int sum = 0;
	for (int k = 0; k < 4; ++k) {
		int v = step(k);
		if (v > c) mix(v + d);
		sum += v;
	}
	return sum + c + d;
}

int main() {
	int sum = run(1, 2);
	std::printf("%d %d\n", sum, state);
}
