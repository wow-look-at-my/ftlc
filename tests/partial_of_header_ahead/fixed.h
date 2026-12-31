#pragma once
#include "trait.h"
template <class T, int N> struct Fixed;
template <class T, int N> struct Fixed {
	T v[N];
#ifdef CHECKED
	T& at(int i) { return v[i < N ? i : N - 1]; }
#endif
};
template <class T, int N> struct Rank<Fixed<T, N>> { static constexpr int value = 10 + N; };
