#pragma once
extern "C" int printf(const char*, ...);
struct Holder { int h; };
inline int tune(...) { return 2; }
template <class T> static T zero = T(1);
template <class T> static int tick(T) { static int n = 0; return ++n; }
