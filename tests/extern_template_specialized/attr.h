#pragma once
extern "C" int printf(const char*, ...);
inline int put(int v) { return v; }
struct Picture { int w, h; };
struct Base { virtual ~Base() {} virtual int write(int k) const = 0; virtual int read(int k) = 0; };
template <class T> struct Attr : Base {
	T value;
	Attr() = default;
	Attr(const T& v);
	int write(int k) const override;
	int read(int k) override;
	static int kind();
};
template <class T> Attr<T>::Attr(const T& v) : value(v) {}
template <class T> int Attr<T>::write(int k) const { return put(value) + k; }
template <class T> int Attr<T>::read(int k) { return value = put(k); }
typedef Attr<Picture> PictureAttr;
#ifndef OWN_PICTURE
extern template struct Attr<Picture>;
#endif
