// A placement new into storage with old bytes gives every container member a valid empty state.
#include <cstdio>
#include <cstring>
#include <deque>
#include <memory>
#include <new>
#include <string>
#include <vector>
template <class T> using Vec = std::vector<T>;
struct Refs {
	void *who;
	Vec<unsigned> nodes;
	Vec<void *> more;
	std::string s;
};
struct Given {
	void *who = nullptr;
	Vec<unsigned> nodes;
	std::string s;
	int n = 3;
};
struct Nested { Given g; Refs r; std::unique_ptr<int> p; Vec<Given> v[3]; };
struct Derived : Nested { int k; Vec<int> z; };
alignas(16) static unsigned char room[1024];
template <class T, class... A> T *make(A &&...a) {
	std::memset(room, 0xee, sizeof room);
	return new (room) T(std::forward<A>(a)...);
}
template <class T> T *plain() {
	std::memset(room, 0xee, sizeof room);
	return new (room) T;
}
template <class T> T *braced() {
	std::memset(room, 0xee, sizeof room);
	return new (room) T{};
}
static void show(const Refs *r) { std::printf("[%zu %zu %zu %zu %zu]", r->nodes.size(), r->nodes.capacity(), r->more.capacity(), r->s.size(), r->nodes.data() ? 1ul : 0ul); }
static void show(const Given *r) { std::printf("[%d %zu %zu %zu %d]", r->who != nullptr, r->nodes.size(), r->nodes.capacity(), r->s.size(), r->n); }
static void show(const Nested *n) { show(&n->g), show(&n->r); std::printf("%d %zu %zu", n->p != nullptr, n->v[0].capacity(), n->v[2].capacity()); }
static void show(const Derived *n) { show((const Nested *)n); std::printf(" %zu", n->z.capacity()); }
#define ALL(T) show(make<T>()), std::printf(" | "), show(plain<T>()), std::printf(" | "), show(braced<T>()), std::puts("")
int main() {
	ALL(Refs);
	ALL(Given);
	ALL(Nested);
	ALL(Derived);
	Refs a{&a, {1, 2}, {}, "x"};
	show(make<Refs>(a)), show(make<Refs>(Refs{nullptr, {1}})), std::puts("");
	std::deque<Refs> d;
	std::vector<Refs> v;
	for (int i = 0; i < 40; ++i) d.emplace_back().nodes.push_back(i), v.emplace_back().nodes.push_back(i);
	show(&d.back()), show(&v.back()), std::puts("");
	std::allocator<Refs> al;
	Refs *p = al.allocate(2);
	std::memset((void *)p, 0xee, 2 * sizeof *p);
	std::construct_at(p), std::uninitialized_default_construct_n(p + 1, 1);
	show(p), show(p + 1), std::puts("");
}
