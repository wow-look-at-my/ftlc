#pragma once
extern "C" int printf(const char*, ...);
template <class T> int lex(const T* p) { return int(sizeof(T)) + *p; }
enum class E : unsigned char { A, B = 4 };
#ifdef MORE
inline int more() { return MORE; }
#endif
static int lex(E e) {
	static int calls = 0;
	return ++calls * 100 + int(e);
}
struct Other { int v; };
int lex(const Other& o);
inline int both(const int* p) { return lex(p) + lex(Other{*p}); }
