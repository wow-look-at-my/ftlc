#define DEL
#define DL 1
#include <type_traits>
#include <vector>
int chk(int v);
struct Key { constexpr Key() = default; Key(int k) { v = (unsigned short)chk(k); } constexpr Key(unsigned short k) : v(k) {}
#ifdef DEL
	constexpr Key(unsigned char) = delete; constexpr operator unsigned char() const = delete;
#endif
	constexpr operator int() const { return v; } constexpr operator unsigned short() const { return v; }
private: unsigned short v = (unsigned short)-1; };
static_assert(std::is_constructible_v<Key, const Key&>, "1"); static_assert(std::is_constructible_v<Key, Key>, "2"); static_assert(std::is_constructible_v<Key, Key&>, "3"); static_assert(std::is_copy_constructible_v<Key>, "5");
static_assert(!std::is_constructible_v<Key, unsigned char> == DL, "6");
struct Kd : Key { int z; }; static_assert(std::is_constructible_v<Kd, const Kd&>, "7");
struct A2 { A2() {} A2(int) {} A2(short) {} operator int() const { return 1; } operator short() const { return 2; } }; static_assert(std::is_constructible_v<A2, const A2&>, "8"); std::vector<A2> va(3); std::vector<A2> vb = va;
int chk(int v) { return v; } int main() {}
