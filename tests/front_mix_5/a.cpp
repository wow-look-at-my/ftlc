// a.cpp holds Slot.

#include <cstdio>
// a delete[]-like `[` on the line after a call, inside a generic builder expression
struct Slot { int h = 0; int w = 0; Slot& Fill(int x) { h = x; return *this; } Slot& operator[](int c) { w = c; return *this; } };
struct Box {
	int n = 0;
	static Slot* MakeSlot() { return new Slot; }
	template <class T> struct Scoped { Slot s; Box* b; Scoped(Box* b) : b(b) {} ~Scoped() { b->n += s.h * 10 + s.w; }
		Scoped& Fill(int x) { s.h = x; return *this; } Scoped& operator[](int c) { s.w = c; return *this; } };
	using Args = Scoped<int>;
	Args AddSlot() { return Args(this); }
	static Slot S() { return Slot(); }
};
Box& operator+(Box& a, const Slot& s) { a.n += s.h + s.w; return a; }
// ?: between a class and its base
struct Base { double x; Base(double x) : x(x) {} };
struct Der : Base { Der(double x) : Base(x) {} Der(const Base& b) : Base(b) {} };
struct Quat { double q; Quat(double q) : q(q) {} };
struct Rot : Quat { Rot(const Quat& q) : Quat(q) {} };
int main(int c, char**) {
	Box b;
	auto build = [&]() {
		b.AddSlot()
		.Fill(2)
		[
			5
		];
		b.AddSlot()
		[
			4
		];
		b + Box::S()
			.Fill(3)
			[
				1
			]
		  + Box::S()
			[ 7 ];
		return b.n;
	};
	printf("%d\n", build());
	const Base cb(1); Der d(2); Quat q(3); Rot r{Quat(4)};
	auto v = c > 1 ? d : cb;
	auto w = c > 1 ? cb : Der(3);
	auto y = c > 1 ? q : r;
	auto z = c > 1 ? Rot(q) : Quat(8);
	printf("%g %g %g %g\n", v.x, w.x, y.q, z.q);
}
