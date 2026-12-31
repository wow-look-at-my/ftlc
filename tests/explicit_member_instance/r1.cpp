#include "r.h"
template <class T, std::enable_if_t<!EnumArr<T> && !ByteArr<T>, int>> int Store::reg(int k, const T& d, int p) { return k * int(sizeof(T)) + p; }
template <class T, std::enable_if_t<!EnumArr<T> && !ByteArr<T>, int>> Store::Handle<T> Store::handle(int k) const { return {}; }
template <class T> Store::Handle<T, std::enable_if_t<!EnumArr<T> && !ByteArr<T>>>::Handle() : s(nullptr) {}
template <class T> int Store::Handle<T, std::enable_if_t<!EnumArr<T> && !ByteArr<T>>>::get() const { return int(sizeof(T)); }
#define INST(...) \
	template int Store::reg<__VA_ARGS__>(int, const __VA_ARGS__&, int); \
	template Store::Handle<__VA_ARGS__>::Handle(); \
	template int Store::Handle<__VA_ARGS__>::get() const; \
	template Store::Handle<__VA_ARGS__> Store::handle<__VA_ARGS__>(int) const;
INST(int)
INST(Arr<int>)
INST(Arr<unsigned char>)
