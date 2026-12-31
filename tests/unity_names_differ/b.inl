int hidden_var = 21;
static int hidden_static = 22;
int hidden_fn() { return 23; }
struct hidden_type { char c[24]; };
enum { hidden_enum = 25 };
int hidden_extern = 26;
namespace core {
int outer_names() { return hidden_var + 100 * hidden_static + 10000 * (hidden_fn() + int(sizeof(hidden_type)) + hidden_enum + hidden_extern); }
int scaled(int a, int b = 30);
static int pick(int v) { return v + 2; }
template <class T> static int choose(T v) { return int(v) + 20; }
static const long limit = 50;
static constexpr long table[] = {1, 2, 3, 4};
struct Job { enum Mode { Slow = 30, Fast }; long pad; Mode mode; int run_b() const { struct Step { long n; long go() const { return n * 3; } }; return int(Step{mode}.go()); } };
enum class Kind { A = 11, B };
static int describe(const Vec& v) { return v.y; }
namespace detail { struct Hold { long h, g; }; }
namespace other { struct Hold { int k = 77; }; }
static int from_directive() { using namespace other; return Hold().k + int(detail::Hold{2, 3}.g); }
}
namespace {
struct Secret { long v = 60, w = 1; int operator+(int k) const { return int(v + w) + k; } };
int secret(Secret s) { return s + 2; }
int counter = 5;
template <class T> int bump(T) { return counter += 2; }
}
using core::Kind;
static bool operator<(const core::Vec& a, const core::Vec& b) { return a.y < b.y; }
int b() {
	core::Vec v{7, 8}, w{9, 1};
	bump(1), bump(2), bump('c');
	return core::scaled(4) + core::pick(1) + core::choose(2.5) + int(core::limit) + int(sizeof(core::table)) + core::Job{0, core::Job::Fast}.run_b() + int(Kind::B)
		+ core::describe(v) + core::from_directive() + secret(Secret()) + counter * 1000 + (v < w) * 10000;
}
