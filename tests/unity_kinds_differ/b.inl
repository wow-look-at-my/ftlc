namespace two { int f(int v) { return v + 20; } struct S { long k = 30; }; namespace deep { inline int g() { return 60; } } }
template <class T> struct Deep { int v, w; };
template <class T> int deep_fn(T) { return 30; }
template <class T> constexpr int deep_var = 40;
template <class T> using DeepAlias = long;
struct DeepClass { int v[5]; };
typedef long DeepType;
namespace sp {
int outer() { return int(sizeof(Deep<int>)) + deep_fn(1) + deep_var<int> + 10 * int(sizeof(DeepAlias<int>)) + 100 * int(sizeof(DeepClass)) + 1000 * int(sizeof(DeepType)); }
namespace al = two::deep;
using two::f;
using two::S;
static int pick = 5;
static int Thing = 7;
static int Role(int v) { return v * 2; }
struct act { int v; act(int a) : v(a + 1000) {} operator int() const { return v; } };
template <class T> concept Good = sizeof(T) == 1;
template <class T> static int graded(T) { return 10; }
template <Good T> static int graded(T) { return 20; }
static constexpr int operator""_v(unsigned long long v) { return int(v) * 3; }
static int Wrap(const char* s) { return s[0]; }
static int Ptr = 9;
struct Other { virtual int id() const { return 2; } virtual ~Other() {} };
static int calls = 50;
static int next() { static int n = 20; return n += 2; }
int b() {
	int q = 3, Good = 1;
	int m = Thing * q;
	int y = (Thing)-1;
	int c = pick<3>(2);
	int z = Ptr<q;
	calls += 3;
	return f(1) + int(S().k) + al::g() + m + Role(4) + y + act(1) + graded(1) + graded('c') + 5_v + Wrap("A") + c + z + Good + Other().id() + calls + next() + next();
}
}
