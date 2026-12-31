#pragma once
extern "C" int printf(const char*, ...);
namespace core {
int scaled(int a, int b);
struct Vec { int x, y; };
template <class T> struct Traits { enum { Rank = 0 }; };
template <class T> int rank_of(const T&) { return Traits<T>::Rank; }
template <class T> struct Printer { int operator()(const T& t) const { return describe(t); } };
}
