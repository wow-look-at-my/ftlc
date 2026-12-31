// The units read this template with other macros, and each one deletes members of an instance.
#ifndef VEC_H
#define VEC_H
template <class T> struct Vec {
	T x, y;
	Vec(T a, T b) : x(a), y(b) {}
	T length() const noexcept;
	const Vec& normalize() noexcept;
	T sum() const { return x + y + EXTRA; }
	T dot(const Vec& o) const;
};
template <class T> T Vec<T>::length() const noexcept { return x * x + y * y; }
template <class T> const Vec<T>& Vec<T>::normalize() noexcept { x /= length(); return *this; }
template <class T> T Vec<T>::dot(const Vec& o) const { return x * o.x + y * o.y; }
template <> short Vec<short>::length() const noexcept = delete;
template <> const Vec<short>& Vec<short>::normalize() noexcept = delete;
template <> inline int Vec<int>::dot(const Vec& o) const { return x * o.x - y * o.y; }
#ifdef MORE
enum { MORE_VALUE = MORE };
#endif
typedef Vec<short> VecS;
typedef Vec<int> VecI;
#endif
