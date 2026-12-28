extern "C" int printf(const char*, ...);
struct Params {
	struct Info { int size; static int count_a() { return Params{10}.in + 1; } };
	struct Link { Params* p; };
	struct Same { int k; int of_a(const Params& p) { return p.in * k; } };
	int in;
};
int a() { Params p{10}; Params::Link l{&p}; return l.p->in + Params::Info::count_a() * 100 + int(sizeof(Params)) + Params::Same{5}.of_a(p); }
