#include <cstdio>
int nested();
namespace Game::Detail {
template <class T>
int fetch(T v) { return int(v) + 10; }
struct Item { int value; };
template <class D>
int each(const Item *Detail, D use) { return use(Detail::fetch(Detail->value)); }
template <class D>
int plain(D v) { return Detail::fetch(v) + Game::Detail::fetch(v); }
}
int main() {
	Game::Detail::Item i{5};
	std::printf("%d %d %d\n", nested(), Game::Detail::each<>(&i, [](int v) { return v * 2; }), Game::Detail::plain(1));
}
