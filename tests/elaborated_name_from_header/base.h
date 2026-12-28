#pragma once
template <class T> struct Ref { T* p; };
struct Base {
	virtual ~Base() = default;
	virtual Ref<class Late> make();
};
