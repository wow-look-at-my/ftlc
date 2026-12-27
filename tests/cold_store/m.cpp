#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "tree.h"

int count_a(int n);
int count_b(int n);

int main() {
	std::map<std::string, std::vector<int>> m;
	for (int k = 0; k < 40; ++k) m["k" + std::to_string(k % 7)].push_back(k);
	int sum = 0;
	for (const auto& [name, v] : m)
		for (int x : v) sum += x * int(name.size());
	std::printf("%d %d %d %d\n", sum, count_a(5), count_b(6), Tree<7>::leaves());
	try {
		check(sum);
	} catch (const Bad& b) {
		std::printf("caught %d\n", b.code);
	}
}
