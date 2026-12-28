extern "C" int printf(const char*, ...); int chk(int v) { return v; }
namespace FB { struct Key { constexpr Key() = default; Key(int k) { v = (unsigned short)chk(k); } constexpr Key(unsigned short k) : v(k) {} constexpr Key(unsigned char) = delete;
	constexpr operator int() const { return v; } constexpr operator unsigned short() const { return v; } constexpr operator unsigned char() const = delete;
private: unsigned short v = (unsigned short)-1; };
inline constexpr Key Inv = Key(); }
struct A { mutable FB::Key id = FB::Inv; int z = 1; };
struct B : A { A a2; B(int q) : A() {} B() {} };
struct C { FB::Key k2{FB::Inv}; FB::Key k3 = 7; A a; const FB::Key k4 = FB::Inv; };
struct D { C c; virtual ~D() {} };
template <class T> struct E { FB::Key id = FB::Inv; T t{}; };
int main() { B b(1), b2; C c; D d; E<int> e; A arr[2]; C* p = new C(); C c2 = c; printf("%d %d %d %d %d %d %d\n", (int)b.id, (int)b2.a2.id, (int)c.k3, (int)d.c.k2, (int)e.id, (int)arr[1].id, (int)p->k4 + (int)c2.k4); }
