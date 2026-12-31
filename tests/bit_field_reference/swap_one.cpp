#include <utility>

struct Flags {
	unsigned used : 31 = 0, last : 1 = 0;
};

int main() {
	using std::swap;
	Flags a;
	unsigned word = 0;
	swap(word, a.used);
}
