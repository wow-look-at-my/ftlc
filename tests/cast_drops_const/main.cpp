// A C cast that drops const gives a modifiable lvalue.
#include <cstdio>
struct M {
	const char* p;
	int n;
	int a[3];
	char* q;
	void set(const char* v) const { (*(const char**)&p) = v; }
	void count(int v) const { *(int*)&n = v; }
	void count2(int v) const { ++*const_cast<int*>(&n) += v; }
	void item(int v) const { ((int*)a)[1] = v; }
	void owner(char* v) const { *(char**)&q = v; }
	void ref(const char* v) const { (const char*&)p = v; }
	void ref2(const char* v) const { const_cast<const char*&>(p) = v; }
};
int main() {
	M m{nullptr, 0, {0, 0, 0}, nullptr};
	char c[] = "own";
	m.set("set"), m.count(4), m.count2(3), m.item(5), m.owner(c);
	printf("%s %d %d %s\n", m.p, m.n, m.a[1], m.q);
	m.ref("ref"), printf("%s\n", m.p);
	m.ref2("ref2"), printf("%s\n", m.p);
	const M* k = &m;
	*(const char**)&k->p = "outer";
	*(int*)&k->n = 9;
	printf("%s %d\n", m.p, m.n);
}
