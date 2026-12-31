#include <cstdio>
#include <stdexcept>
int left = 0;
struct Part { int v = 1; Part() { ++left; } ~Part() { --left; } };
constexpr int parse(const char* s, int n) { int r = 0; for (int i = 0; i < n; ++i) { if (s[i] == 33) throw 1; r += s[i] == 98; } return r; }
struct Lazy {
	int n;
	template <int N> constexpr Lazy(const char (&s)[N]) : n(parse(s, N)) {}
};
struct Holder {
	Part a, b;
	Part* more = nullptr;
	explicit Holder(int k) : more(new Part) {
		static const Lazy name("abcb");
		static const Lazy other("bb");
		if (k == 0) throw std::runtime_error("no");
		a.v = name.n * 10 + other.n + k;
	}
	~Holder() { delete more; }
};
int main() {
	Holder h(5);
	std::printf("%d %d\n", h.a.v, left);
	try { Holder bad(0); } catch (const std::exception& e) { std::printf("%s %d\n", e.what(), left); }
}
