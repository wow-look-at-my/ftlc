#pragma once
extern "C" int printf(const char*, ...);
typedef NUM Num;
enum { SIZE = SZ };
template <class T> static int tsize(T) { return sizeof(Num) * 10 + SIZE; }
template <class T> struct Box { T t; Num n; static int size() { return sizeof(Num); } };
static inline int isize() { return sizeof(Num) + SIZE; }
