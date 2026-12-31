#pragma once
#include <cstddef>
struct Slot {
	void* at;
};
// Every unit sees this overload. Only one unit sees the replacements.
inline void* operator new(std::size_t, const Slot& s) { return s.at; }
inline void operator delete(void*, const Slot&) {}
template <class T> struct Own {
	T* p;
	explicit Own(T* q) : p(q) {}
	Own(const Own&) = delete;
	~Own() { delete p; }
};
template <class T> struct OwnMany {
	T* p;
	explicit OwnMany(int n) : p(new T[n]) {}
	OwnMany(const OwnMany&) = delete;
	~OwnMany() { delete[] p; }
};
struct Base {
	int a = 1;
	virtual ~Base() {}
};
struct Named : Base {
	int b[8] = {};
};
struct alignas(64) Wide {
	int c[4] = {};
};
template <class T> T* make() { return new T; }
