#include "box.h"
namespace {
struct Local { char c; };
}
struct Item { int k; struct In { int z; }; };
static int read_item(Item* p) { return p->k; }
int (*hook)(Item*) = read_item;
int own_hook(int (*f)(Item), Item i) { return f(i); }
int a() {
	Box<Item> b{{{1}, {2}}};
	Box<Local> l{};
	Box<Item::In> n{};
	return own_hook([](Item i) { return i.k * 2; }, b.items[0]) + bytes_of(b) + first(&b.last())->k + bytes_of(l) * 3 + bytes_of(n) * 5 + id<Item> * 100000 + Same<Item, Item>::value;
}
