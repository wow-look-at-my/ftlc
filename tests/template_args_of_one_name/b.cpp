#include "box.h"
namespace {
struct Local { long c[3]; };
}
struct Item { long k[4]; struct In { long z[2]; }; };
extern int (*hook)(Item*);
int call_hook(int (*f)(Item), Item i) { return f(i); }
int b() {
	int seven = 7;
	Box<Item> b{{{{1}}, {{7}}}};
	Box<Local> l{};
	Box<Item::In> n{};
	return call_hook([](Item i) { return int(i.k[0]) * 2; }, b.items[1]) + hook((Item*)&seven) + bytes_of(b) + int(first(&b.last())->k[0]) + bytes_of(l) * 3 + bytes_of(n) * 5 + id<Item> * 100000 + Same<Item, Item>::value;
}
