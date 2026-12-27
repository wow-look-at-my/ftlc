#include <algorithm>
#include <any>
#include <array>
#include <bitset>
#include <charconv>
#include <chrono>
#include <concepts>
#include <cstdint>
#include <deque>
#include <expected>
#include <format>
#include <functional>
#include <iomanip>
#include <iostream>
#include <list>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <print>
#include <queue>
#include <ranges>
#include <set>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <typeinfo>
#include <unordered_map>
#include <variant>
#include <vector>

struct Shape {
	virtual ~Shape() = default;
	virtual double area() const = 0;
	virtual std::string name() const { return "shape"; }
};
struct Circle : Shape {
	double r;
	explicit Circle(double r) : r(r) {}
	double area() const override { return 3.141592653589793 * r * r; }
	std::string name() const override { return "circle"; }
};
struct Rect : Shape {
	double w, h;
	Rect(double w, double h) : w(w), h(h) {}
	double area() const override { return w * h; }
};
struct A { virtual ~A() {} int a = 1; };
struct B : virtual A { int b = 2; };
struct C : virtual A { int c = 3; };
struct D : B, C { int d = 4; };

template <typename T>
concept Numeric = std::integral<T> || std::floating_point<T>;
template <Numeric T>
constexpr T sq(T x) { return x * x; }
constexpr int fact(int n) { return n <= 1 ? 1 : n * fact(n - 1); }
static_assert(fact(10) == 3628800);

template <typename... Ts>
struct overloaded : Ts... { using Ts::operator()...; };

struct Counter {
	static inline int live = 0;
	int id;
	Counter(int id) : id(id) { ++live; }
	Counter(const Counter& o) : id(o.id) { ++live; }
	Counter(Counter&& o) noexcept : id(o.id) { o.id = -1; ++live; }
	Counter& operator=(const Counter& o) { id = o.id; return *this; }
	Counter& operator=(Counter&& o) noexcept { id = o.id; o.id = -1; return *this; }
	~Counter() { --live; }
};

std::expected<int, std::string> parse(std::string_view s) {
	int v = 0;
	auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
	if (ec != std::errc() || p != s.data() + s.size()) return std::unexpected(std::format("bad '{}'", s));
	return v;
}

struct Thrower {
	int n;
	~Thrower() { std::cout << "~Thrower " << n << "\n"; }
};
int deep(int n) {
	Thrower t{n};
	if (n == 0) throw std::out_of_range("bottom");
	return deep(n - 1) + 1;
}

struct Self {
	int v = 7;
	template <typename S>
	auto&& get(this S&& self) { return std::forward<S>(self).v; }
};

int main() {
	std::vector<std::unique_ptr<Shape>> shapes;
	shapes.push_back(std::make_unique<Circle>(1.5));
	shapes.push_back(std::make_unique<Rect>(2, 3.5));
	for (auto& s : shapes) std::cout << s->name() << " " << std::fixed << std::setprecision(4) << s->area() << " " << (dynamic_cast<Circle*>(s.get()) != nullptr) << "\n";

	D d;
	A* ap = &d;
	std::cout << ap->a << static_cast<B&>(d).b << dynamic_cast<C*>(ap)->c << dynamic_cast<D&>(*ap).d << " " << (typeid(*ap) == typeid(D)) << "\n";

	std::println("{} {} {:.3f} {:>8} {:#x} {:08.3f} {:+} {}", sq(7), sq(1.5), 2.0 / 3, "right", 255, 3.14159, 42, true);
	std::cout << std::format("{:*^15}|{:<6}|{:e}|{}", "mid", 12, 123456.789, 'c') << "\n";

	std::variant<int, double, std::string> v = std::string("hi");
	for (auto x : {std::variant<int, double, std::string>{1}, {2.5}, {std::string("s")}}) {
		std::visit(overloaded{[](int i) { std::cout << "int " << i; }, [](double d) { std::cout << "dbl " << d; }, [](const std::string& s) { std::cout << "str " << s; }}, x);
		std::cout << ";";
	}
	std::cout << v.index() << "\n";

	auto r = std::views::iota(1, 50) | std::views::filter([](int i) { return i % 3 == 0; }) | std::views::transform([](int i) { return i * i; }) | std::views::take(6);
	std::cout << std::ranges::fold_left(r, 0L, std::plus{}) << " ";
	std::vector<std::string> words{"pear", "apple", "fig", "banana", "kiwi"};
	std::ranges::sort(words, {}, &std::string::size);
	for (auto&& [i, w] : std::views::enumerate(words)) std::cout << i << ":" << w << " ";
	for (auto [a, b] : std::views::zip(words, std::views::iota(10))) std::cout << a[0] << b;
	std::cout << "\n";

	std::map<std::string, std::vector<int>> m;
	std::unordered_map<int, std::string> um;
	for (int i = 0; i < 20; i++) { m[i % 2 ? "odd" : "even"].push_back(i * i); um[i] = std::to_string(i * 3); }
	long total = 0;
	for (auto& [k, vec] : m) { std::cout << k << "=" << vec.size() << "," << vec.back() << " "; }
	for (int i = 0; i < 20; i++) total += std::stol(um.at(i));
	std::cout << total << "\n";

	{
		std::vector<Counter> cs;
		for (int i = 0; i < 100; i++) cs.emplace_back(i);
		std::deque<Counter> dq(cs.begin(), cs.begin() + 10);
		std::list<Counter> l(dq.rbegin(), dq.rend());
		cs.erase(cs.begin() + 5, cs.begin() + 50);
		std::cout << Counter::live << " " << cs.size() << " " << l.front().id << "\n";
	}
	std::cout << "live after scope " << Counter::live << "\n";

	for (auto s : {"123", "12x", "", "-45"}) {
		auto e = parse(s);
		std::cout << (e ? std::to_string(*e) : e.error()) << "|";
	}
	std::cout << "\n";

	try {
		deep(3);
	} catch (const std::logic_error& e) {
		std::cout << "caught " << e.what() << " " << typeid(e).name() << "\n";
	}
	try {
		std::vector<int> vv(3);
		vv.at(10) = 1;
	} catch (const std::exception& e) {
		std::cout << "at threw\n";
	}
	try {
		std::any a = 5;
		std::cout << std::any_cast<int>(a) << std::any_cast<std::string>(a);
	} catch (const std::bad_any_cast&) {
		std::cout << " bad_any_cast\n";
	}

	std::function<int(int)> fib = [&](int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); };
	std::priority_queue<std::pair<int, std::string>> pq;
	pq.emplace(3, "c"); pq.emplace(9, "z"); pq.emplace(5, "m");
	std::bitset<70> bs(0xF0F0F0F0F0ULL);
	bs <<= 9;
	std::ostringstream os;
	os << std::hex << std::showbase << 48879 << " " << std::setw(8) << std::setfill('.') << std::left << 77 << std::dec << std::boolalpha << true;
	std::cout << fib(20) << " " << pq.top().second << " " << bs.count() << " " << bs.to_string().substr(0, 20) << " " << os.str() << "\n";

	std::array<int, 8> arr{5, 3, 8, 1, 9, 2, 7, 4};
	std::span<int> sp(arr);
	std::ranges::nth_element(sp, sp.begin() + 3);
	std::set<int> st(arr.begin(), arr.end());
	auto [lo, hi] = std::ranges::minmax(arr);
	std::tuple<int, std::string, double> tp{1, "two", 3.0};
	Self self;
	const Self cself;
	std::cout << sp[3] << " " << *st.lower_bound(6) << " " << lo << hi << " " << std::get<1>(tp) << " " << self.get() << cself.get() << " " << std::gcd(84, 36) << " " << std::midpoint(3, 10) << "\n";

	using namespace std::chrono;
	auto ymd = year_month_day{2026y / December / 27d};
	std::cout << sys_days{ymd}.time_since_epoch().count() << " " << weekday{sys_days{ymd}}.c_encoding() << " " << duration_cast<minutes>(3h + 125s).count() << " " << std::format("{:%Y-%m-%d}", ymd) << "\n";
	std::uint64_t h = 1469598103934665603ULL;
	for (unsigned char ch : std::string_view("the quick brown fox")) h = (h ^ ch) * 1099511628211ULL;
	std::cout << h << " " << std::popcount(h) << " " << std::rotl(h, 13) << " " << std::bit_ceil(1000u) << "\n";
}
