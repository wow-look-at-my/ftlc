#include <type_traits>
struct S { int k; S(const char*); ~S(); }; struct X;
template <class T> struct O { static constexpr bool b = sizeof(T) > 0; int k; O(); O(const O&) requires (b && std::is_copy_constructible_v<T>); O(const O&) requires (!std::is_copy_constructible_v<T>) = delete; };
template <class... T> struct Tb; template <class A, class B> struct Tb<A, B> { A a; B b; Tb(const Tb&) = default; Tb() = default; };
template <class... T> struct Tu : Tb<T...> { template <class... A> requires (sizeof...(A) != 1 && (std::is_constructible_v<T, A&&> && ...)) Tu(A&&... a) {} template <class... Q> requires (std::is_constructible_v<T, const Q&> && ...) Tu(const Tu<Q...>& o) {} Tu() requires (std::is_default_constructible_v<T> && ...) = default; Tu(const Tu&) = default; friend bool operator==(const Tu& a, const Tu& b) { return true; } };
template <class A, class B> using Pr = Tu<A, B>;
void f(const Pr<S, O<X>>& L); struct X { int s; ~X() {} }; static_assert(std::is_copy_constructible_v<O<X>>, "OX"); static_assert(std::is_copy_constructible_v<Pr<S, O<X>>>, "P");
int main() {}
