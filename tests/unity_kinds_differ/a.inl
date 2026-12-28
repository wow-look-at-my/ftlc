namespace one { int f(int v) { return v + 1; } struct S { int k = 1; }; namespace deep { inline int g() { return 5; } } }
namespace sp {
namespace al = one::deep;
using one::f;
using one::S;
template <int N> int pick(int v) { return v * N; }
typedef int Thing;
struct Role { int r; };
int act(int v) { return v + 100; }
template <class T> concept Good = sizeof(T) == 4;
template <class T> int graded(T) { return 1; }
template <Good T> int graded(T) { return 2; }
constexpr long operator""_u(unsigned long long v) { return long(v) * 2; }
template <class T> struct Wrap { T v; Wrap(T a) : v(a) {} };
Wrap(char) -> Wrap<int>;
template <class T> using Ptr = T*;
struct Base { virtual int id() const { return 1; } virtual ~Base() {} };
template <class T> struct Deep { int v; };
template <class T> int deep_fn(T) { return 3; }
template <class T> constexpr int deep_var = 4;
template <class T> using DeepAlias = char;
struct DeepClass { int v; };
typedef char DeepType;
static int calls = 0;
static int next() { static int n = 10; return ++n; }
int a() {
	int thing = 6, * p = &thing;
	Thing * q = p;
	Role x{3};
	int y = (Thing)-1;
	Ptr<int> z = q;
	calls += 2;
	return f(1) + S().k + al::g() + pick<3>(2) + *q + x.r + y + act(1) + graded(1) + graded('c') + int(5_u) + int(sizeof(Wrap(char(1)))) + *z + Base().id() + calls + next() + next();
}
}
