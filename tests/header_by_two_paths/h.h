#pragma once
extern "C" int printf(const char*, ...);
constexpr int length(const char* s) { int n = 0; while (s[n]) ++n; return n; }
#ifdef MORE
inline int more() { return MORE; }
#endif
struct Shadow {
	int v = 3;
	int check(int k) const { return k > 100 ? length(__FILE__) : k + v; }
	int user() const;
};
struct Holder { Shadow s; int get() const { return s.user(); } };
int total(const Holder& h);
