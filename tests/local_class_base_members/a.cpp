extern "C" int printf(const char*, ...);
template <class T> struct Sig { using Type = T; };
template <class F> int disp(int k, F&& f) { static int x = 4; if (k == 1) return f(Sig<int>{}, &x); return f(Sig<short>{}, &x); }
int go(bool b, int k) {
	if (b) { if (const int* p = &k; *p) { return 1; } else { return 2; } }
	else
	{
		return disp(k, [](auto S, const auto* p) -> int
		{
			using TA = typename decltype(S)::Type;
			return int(sizeof(TA)) + *p;
		});
	}
}
struct IBase { static constexpr unsigned SAMPLE_COUNT = 8; virtual ~IBase() = default; virtual int g(int (&o)[SAMPLE_COUNT]) const = 0; };
namespace Q { struct IBase2 { static constexpr int SC = 4; }; struct LP { static constexpr unsigned RC = 8; }; }
struct Cl { int st() const; };
int Cl::st() const {
	using namespace Q;
	struct L : public IBase { static_assert(SAMPLE_COUNT == LP::RC); virtual int g(int (&o)[SAMPLE_COUNT]) const { return sizeof(o); } };
	int a[8]; L l; const IBase& b = l; return b.g(a);
}
struct Hid { static constexpr int SC = 3, own = 5; int m() const { return 0; } int f(); };
struct Bz { enum { SC = 7 }; };
int Hid::f() { struct L : Bz { char a[SC]; struct In { char b[SC + own]; } in; static_assert(SC == 7); }; return sizeof(L) * 100 + SC; }
int main() { printf("%d ", Hid().f()); printf("%d %d %d %d\n", go(true, 1), go(false, 1), go(false, 2), Cl().st()); }
