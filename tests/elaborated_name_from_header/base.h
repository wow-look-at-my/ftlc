#pragma once
#ifdef OTHER
inline int other = 1;
#endif
template <class T> struct Ref { T* p; };
struct Base {
	virtual ~Base() = default;
	virtual Ref<class Late> make();
};
