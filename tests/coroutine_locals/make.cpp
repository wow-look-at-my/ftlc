#include "co.h"
Gen<int> squares(int from, int to) {
	int sum = 0;
	for (int k = from; k < to; ++k) {
		int sq = k * k;
		sum += sq;
		co_yield sq;
	}
	co_yield -sum;
}
Gen<std::string> words(std::vector<std::string> list, int times) {
	for (int t = 0; t < times; ++t)
		for (const std::string &w : list) {
			std::string both = w + std::to_string(t);
			co_yield both + "!";
			if (both.size() > 6) co_yield both;
		}
}
Job add_up(Queue &q, int from, int n, int &out) {
	long total = 0;
	int last[3] = {from, from + 1, from + 2};
	for (int k = 0; k < n; ++k) {
		int got = co_await Turn{q, from + k};
		last[k % 3] += got;
		total += got ^ last[(k + 1) % 3];
	}
	out = int(total);
}
