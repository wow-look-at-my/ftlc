#include <utility>

struct Flags {
	unsigned used : 31 = 0, last : 1 = 0;
	void swap(Flags& other) { std::swap(used, other.used); }
};

int main() {
	Flags a, b;
	a.swap(b);
}
