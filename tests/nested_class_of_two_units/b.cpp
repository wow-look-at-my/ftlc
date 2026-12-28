struct Params {
	struct Info { int size; static int count_b() { return Params{20, 3}.out + 2; } };
	struct Same { int k; int of_b(const Params& p) { return p.in * k; } };
	long out;
	int in;
};
int b() { Params p{20, 3}; return Params::Info::count_b() * 100 + int(sizeof(Params)) + Params::Same{5}.of_b(p); }
