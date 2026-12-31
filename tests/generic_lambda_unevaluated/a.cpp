extern "C" int printf(const char*, ...);
template <class T> struct Sig { using Type = T; };
template <int N> struct I { static constexpr int v = N; };
template <class F> int disp(int k, F&& f) {
	using R = decltype(f(static_cast<Sig<int>*>(nullptr), &k));
	if (k == 9) return R{};
	if (k & 1) return f(Sig<short>{}, &k);
	return f(Sig<int>{}, &k);
}
template <class F> int same(int k, F&& f) {
	using R = decltype(f(Sig<int>{}, &k));
	static_assert(noexcept(f(Sig<int>{}, &k)) == false);
	R r = f(Sig<int>{}, &k);
	return r + sizeof(f(Sig<char>{}, &k));
}
constexpr auto sq = [](auto x) -> int { return x * x; };
template <class T> auto fw(T t) -> decltype(sq(t)) { return sq(t); }
int main() {
	auto L = [](auto S, const auto* p) -> int { using TA = typename decltype(S)::Type; static int n = 0; return ++n * 100 + sizeof(TA) * 10 + *p; };
	printf("%d %d %d ", disp(2, L), disp(3, L), disp(9, L));
	printf("%d %d ", same(1, L), decltype(I<sq(5)>{})::v);
	decltype(sq(2L)) q = sq(2L);
	printf("%d %d %d\n", q, fw(6), fw(2.5));
}
