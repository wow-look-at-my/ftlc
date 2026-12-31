#pragma once
extern "C" int printf(const char*, ...);
template <int N> struct Room;
template <class T, class R = Room<8>> class Arr;
template <int N> struct Room { static constexpr int size = N; };
template <class T, class R> class Arr {
public:
	T v[R::size] = {};
	T sum() const { T s = T(); for (T x : v) s += x; return s; }
};
namespace geo { struct Smooth { template <class T, int N> int run(Arr<T>* out, const Arr<int>& dims); }; }
