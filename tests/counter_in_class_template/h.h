#pragma once
#define JOIN2(a, b) a##b
#define JOIN(a, b) JOIN2(a, b)
template <class T> struct Holder {
	T t{};
	enum { JOIN(field, __COUNTER__) = __COUNTER__ };
	int size() const { return sizeof(T); }
	inline friend int peek(const Holder& h) { return int(h.t) + 1; }
};
struct User { Holder<long> h; };
int size_in_a(const User& u);
