#pragma once
#ifdef MORE
inline int more() { return MORE; }
#endif
struct Base { virtual int get() const = 0; virtual ~Base() {} };
template <class T> T&& pass(T& t) { return static_cast<T&&>(t); }
template <class T, class... A> T* make(A&&... a) { return new T(pass<A>(a)...); }
template <class S, S f> struct Helper;
template <class T> struct Creates {
	template <class U> static char check(Helper<Base* (*)(int), &U::create>*);
	template <class U> static int check(...);
	static constexpr bool value = sizeof(check<T>(nullptr)) == 1;
};
template <class T> struct Node {
	static_assert(Creates<T>::value);
	using Create = Base* (*)(int);
	Create create = &T::create;
};
struct Entry { int (*run)(int); Entry* next; static inline Entry* all = nullptr; Entry(int (*f)(int)) : run(f), next(all) { all = this; } };
