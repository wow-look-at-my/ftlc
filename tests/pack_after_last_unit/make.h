#pragma once
#ifdef MORE
inline int more() { return MORE; }
#endif
struct Base { virtual int get() const = 0; virtual ~Base() {} };
template <class T> T&& pass(T& t) { return static_cast<T&&>(t); }
template <class T, class... A> T* make(A&&... a) { return new T(pass<A>(a)...); }
template <class T> struct Node {
	using Create = Base* (*)(int);
	Create create = &T::create;
};
struct Entry { int (*run)(int); Entry* next; static inline Entry* all = nullptr; Entry(int (*f)(int)) : run(f), next(all) { all = this; } };
