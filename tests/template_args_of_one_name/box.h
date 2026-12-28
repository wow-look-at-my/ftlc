#pragma once
extern "C" int printf(const char*, ...);
template <class T> struct Box {
	T items[2];
	int bytes() const { return int(sizeof(items)); }
	T& last() { return items[1]; }
};
template <class T> int bytes_of(const Box<T>& b) { return b.bytes() + int(sizeof(T)) * 1000; }
template <class T> T* first(T* p) { return p; }
template <class T, class U> struct Same { static constexpr bool value = false; };
template <class T> struct Same<T, T> { static constexpr bool value = true; };
template <class T> int id = int(sizeof(T));
