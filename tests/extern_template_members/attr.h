// `extern template class` stops the instantiation of the members that are not inline.
#ifndef ATTR_H
#define ATTR_H
struct X { int n; };
struct Y { int n; };
struct Base { virtual ~Base() {} virtual int write() const = 0; };
template <class T> struct Attr : Base {
	T _value;
	Attr() = default;
	Attr(const T& v);
	virtual ~Attr();
	T& value();
	int write() const override;
	struct In { T t; int twice() const; };
};
template <class T> Attr<T>::Attr(const T& v) : _value(v) {}
template <class T> Attr<T>::~Attr() {}
template <class T> inline T& Attr<T>::value() { return _value; }
template <class T> int Attr<T>::write() const { return put(_value); }
template <class T> int Attr<T>::In::twice() const { return 2 * put(t); }
template <> int Attr<Y>::write() const;
extern template struct Attr<X>;
extern template struct Attr<Y>;
#endif
