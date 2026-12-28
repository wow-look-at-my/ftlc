#include <cstdio>
#include <atomic>
// `struct API ::A::B<void>` specialisation from outside, with an attribute between
namespace M { template <class T> struct Info { static_assert(sizeof(T) == 0); };
template <class T> const void* Id() { return Info<T>::GetId(); } }
#define API __attribute__((visibility("default")))
#define DECL(A, T) template<> struct A ::M::Info<T> { typedef T Type; static A const T* const& Ptr(); static A T* P; static const void* GetId(); static A const char* const Name; }
DECL(API, void);
DECL(API, bool);
#define DEF(T) T* ::M::Info<T>::P = nullptr; const void* ::M::Info<T>::GetId() { return &::M::Info<T>::P; } const char* const ::M::Info<T>::Name = #T;
DEF(void)
DEF(bool)
// self reference attribute argument in a constructor with braces
struct Handle { static std::atomic<unsigned long> N; };
template <class Tr> struct TH { static std::atomic<unsigned long> Next; };
template <class T> struct TAt { T v; TAt() = default; constexpr TAt(T x) : v(x) {} TAt(const TAt&) = delete; T get() { return v; } };
template <class Tr> struct RH { static TAt<unsigned long> Next; };
template <class Tr> TAt<unsigned long> RH<Tr>::Next = 1;
enum class E : unsigned short { A = 3 };
void from(unsigned short& o) { o = 9; }
void lex(E& Out) {
	__underlying_type(E) Tmp = static_cast<__underlying_type(E)>(Out);
	from(Tmp);
	Out = static_cast<E>(Tmp);
}
struct Tracker { template <class F> Tracker(F&& f) : v(f()) {} int v; };
template <class T> struct Registry { struct St2 { using Fn = int (*)(); St2(Fn f) : v(f()) {} int v; }; Registry() : t([]() { return (int)sizeof(T); }) {} St2 t; };
int main() {
	printf("%s %d\n", M::Info<bool>::Name, M::Id<bool>() != M::Id<void>());
	printf("%lu\n", RH<int>::Next.get());
	E e = E::A; lex(e); printf("%d\n", (int)e);
	Registry<long> r; printf("%d\n", r.t.v);
}
