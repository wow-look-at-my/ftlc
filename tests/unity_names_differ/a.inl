namespace core {
int scaled(int a, int b = 2);
int scaled(int a, int b) { return a * b; }
static int pick(int v) { return v + 1; }
int hidden_var = 11;
static int hidden_static = 12;
int hidden_fn() { return 13; }
struct hidden_type { char c[14]; };
enum { hidden_enum = 15 };
extern int hidden_extern;
int hidden_extern = 16;
template <class T> static int choose(T v) { return int(v) + 10; }
static const int limit = 5;
static constexpr int table[] = {1, 2, 3};
struct Job { enum Mode { Slow = 3, Fast }; Mode mode; int run_a() const { struct Step { int n; int go() const { return n * 2; } }; return Step{mode}.go(); } };
enum class Kind { A = 1, B };
static int describe(const Vec& v) { return v.x; }
namespace detail { inline int tag() { return 100; } struct Hold { int h; }; }
using namespace detail;
static int from_directive() { return Hold{1}.h; }
}
namespace {
struct Secret { int v = 6; int operator+(int k) const { return v + k; } };
int secret(Secret s) { return s + 1; }
int counter = 0;
template <class T> int bump(T) { return ++counter; }
}
using core::Kind;
static bool operator<(const core::Vec& a, const core::Vec& b) { return a.x < b.x; }
int a() {
	core::Vec v{7, 8}, w{9, 1};
	bump(1), bump(2), bump('c');
	return core::hidden_var * 0 + core::scaled(4) + core::pick(1) + core::choose(2.5) + core::limit + int(sizeof(core::table))+ core::Job{core::Job::Fast}.run_a() + int(Kind::B)
		+ core::describe(v) + core::detail::tag() + core::from_directive() + secret(Secret()) + counter * 1000 + (v < w) * 10000;
}
