#include <cstdio>
#include <type_traits>
template <class T> struct Arr { T v[2]; using Elem = T; };
template <class E> struct AsByte { unsigned char b; };
template <class T> inline constexpr bool ByteArr = false;
template <class E> inline constexpr bool ByteArr<Arr<AsByte<E>>> = true;
template <class T> inline constexpr bool EnumArr = false;
template <class E> inline constexpr bool EnumArr<Arr<E>> = std::is_enum_v<E>;
struct Store {
	template <class T, class = void> struct Handle;
	template <class T> struct Handle<T, std::enable_if_t<!EnumArr<T> && !ByteArr<T>>> { Handle(); int get() const; Store* s; };
	template <class T, std::enable_if_t<!EnumArr<T> && !ByteArr<T>, int> = 0> int reg(int k, const T& d, int p = 1);
	template <class T, class = std::enable_if_t<EnumArr<T>>, int = 0, int = 0> int reg(int k, const T& d, int p = 1) { using U = std::underlying_type_t<typename T::Elem>; return reg<Arr<U>>(k, (const Arr<U>&)d, p); }
	template <class T, class = std::enable_if_t<ByteArr<T>>, int = 0, int = 0, int = 0> int reg(int k, const T& d, int p = 1) { return reg<Arr<unsigned char>>(k, (const Arr<unsigned char>&)d, p); }
	template <class T, std::enable_if_t<!EnumArr<T> && !ByteArr<T>, int> = 0> Handle<T> handle(int k) const;
	template <class T, class = std::enable_if_t<EnumArr<T>>, int = 0, int = 0> Handle<T> handle(int k) const { return (Handle<T>)handle<Arr<int>>(k); }
	template <class T, class = std::enable_if_t<ByteArr<T>>, int = 0, int = 0, int = 0> Handle<T> handle(int k) const { return (Handle<T>)handle<Arr<unsigned char>>(k); }
};
enum class Col { R, G };
