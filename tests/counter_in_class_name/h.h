#pragma once
extern "C" int printf(const char*, ...);
#define JOIN2(a, b) a##b
#define JOIN(a, b) JOIN2(a, b)
#define TIMED(x) Timed JOIN(x, __COUNTER__){&total}
struct Timed { int* p; ~Timed() { *p += 3; } };
#ifdef MORE
inline int more() { return MORE; }
#endif
struct Owner {
	static inline int total = 0;
	Owner() { TIMED(scope_); total += 10; }
	int get() const;
};
int use(const Owner& o);
