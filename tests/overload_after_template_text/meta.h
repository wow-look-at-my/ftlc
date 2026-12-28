#pragma once
extern "C" int printf(const char*, ...);
#ifdef MORE
inline int more() { return MORE; }
#endif
template <class T> int info(const T*) { return -1000; }
template <class T> struct Meta { static int get() { return info((T*)nullptr); } };
