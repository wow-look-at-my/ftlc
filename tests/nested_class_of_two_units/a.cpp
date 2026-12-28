extern "C" int printf(const char*, ...);
struct Params {
	struct Info { int size; static int count_a() { return Params{10}.in + 1; } };
	struct Tag { enum { No = 0 }; };
	typedef void* Fn;
	typedef Fn(*Member)(Tag, int*);
	static Fn get(Tag, int* n) { *n += 5; return nullptr; }
	typedef Tag Last;
	static int members_a() { int n = 1; Fn f = (Fn)(Member)get; reinterpret_cast<Member>(f)(Last(), &n); reinterpret_cast<Member>(f)(Tag(), &n); return n; }
	struct Link { Params* p; };
	struct Same { int k; int of_a(const Params& p) { return p.in * k; } };
	int in;
};
int a() { Params p{10}; Params::Link l{&p}; return Params::members_a() + l.p->in + Params::Info::count_a() * 100 + int(sizeof(Params)) + Params::Same{5}.of_a(p); }
