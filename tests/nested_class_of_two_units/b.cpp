struct Params {
	struct Info { int size; static int count_b() { return Params{20, 3}.out + 2; } };
	struct Tag { enum { No = 0 }; };
	typedef void* Fn;
	typedef Fn(*Member)(Tag, int*);
	static Fn get(Tag, int* n) { *n += 5; return nullptr; }
	typedef Tag Last;
	static int members_b() { int n = 1; Fn f = (Fn)(Member)get; reinterpret_cast<Member>(f)(Last(), &n); reinterpret_cast<Member>(f)(Tag(), &n); return n; }
	struct Link { Params* p; };
	struct Same { int k; int of_b(const Params& p) { return p.in * k; } };
	long out;
	int in;
};
int b() { Params p{20, 3}; Params::Link l{&p}; return Params::members_b() + l.p->in + Params::Info::count_b() * 100 + int(sizeof(Params)) + Params::Same{5}.of_b(p); }
