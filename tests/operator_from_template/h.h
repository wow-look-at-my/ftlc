#pragma once
extern "C" int printf(const char*, ...);
struct Slot { int n = 0; };
template <class T> struct Arr { T d[2]; };
struct Ar { int k = 0; };
template <class T> inline void operator<<(Slot& s, Arr<T>& a) { for (T& t : a.d) s << t; }
inline void operator<<(Slot& s, int& v) { s.n += v; }
template <class T> inline Ar& operator<<(Ar& s, Arr<T>& a) { for (T& t : a.d) s << t; return s; }
