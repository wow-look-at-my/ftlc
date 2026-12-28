#include <cstdio>

#include "h.h"

int main() {
	Tree<int, Volume<char>> a;
	Tree<int, Volume<short>> b;
	std::printf("%d %d %d %d %d\n", a.find(1), b.find(1), a.find(1L), b.each(char(1)), b.own(1.0));
}
