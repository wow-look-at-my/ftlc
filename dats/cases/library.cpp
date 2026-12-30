#include <atomic>
#include <condition_variable>
#include <coroutine>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <future>
#include <generator>
#include <iostream>
#include <mutex>
#include <random>
#include <regex>
#include <string>
#include <thread>
#include <vector>

std::generator<long> fibs(int n) {
	long a = 0, b = 1;
	for (int i = 0; i < n; i++) {
		co_yield a;
		long t = a + b;
		a = b;
		b = t;
	}
}

struct Task {
	struct promise_type {
		int value = 0;
		Task get_return_object() { return Task{std::coroutine_handle<promise_type>::from_promise(*this)}; }
		std::suspend_always initial_suspend() { return {}; }
		std::suspend_always final_suspend() noexcept { return {}; }
		void return_value(int v) { value = v; }
		void unhandled_exception() { std::terminate(); }
	};
	std::coroutine_handle<promise_type> h;
	~Task() { if (h) h.destroy(); }
	int run() { while (!h.done()) h.resume(); return h.promise().value; }
};
Task compute(int n) {
	int s = 0;
	for (int i = 1; i <= n; i++) {
		s += i;
		co_await std::suspend_always{};
	}
	co_return s;
}

thread_local int tl = 0;

int main() {
	long s = 0;
	for (long f : fibs(40)) s += f;
	std::cout << s << " " << compute(100).run() << "\n";

	std::atomic<long> counter{0};
	long plain = 0;
	std::mutex mu;
	std::vector<std::thread> ts;
	for (int t = 0; t < 8; t++)
		ts.emplace_back([&, t] {
			for (int i = 0; i < 50000; i++) {
				counter.fetch_add(1, std::memory_order_relaxed);
				std::lock_guard g(mu);
				plain += t;
				tl++;
			}
		});
	for (auto& t : ts) t.join();
	std::cout << counter << " " << plain << " " << tl << "\n";

	std::promise<int> p;
	auto fut = p.get_future();
	std::condition_variable cv;
	bool ready = false;
	std::thread prod([&] {
		{
			std::lock_guard g(mu);
			ready = true;
		}
		cv.notify_one();
		p.set_value(99);
	});
	{
		std::unique_lock lk(mu);
		cv.wait(lk, [&] { return ready; });
	}
	auto as = std::async(std::launch::async, [](int a, int b) { return a * b; }, 6, 7);
	std::cout << fut.get() << " " << as.get() << "\n";
	prod.join();
	try {
		auto bad = std::async(std::launch::async, []() -> int { throw std::runtime_error("from thread"); });
		bad.get();
	} catch (const std::runtime_error& e) {
		std::cout << "caught " << e.what() << "\n";
	}

	std::mt19937 gen(12345);
	std::mt19937_64 gen64(777);
	unsigned long acc = 0;
	for (int i = 0; i < 1000; i++) acc ^= gen() + gen64();
	std::cout << acc << "\n";

	std::regex re(R"((\w+)@(\w+)\.(com|org))");
	std::string text = "mail bob@example.com and alice@site.org or bad@x.net";
	for (std::sregex_iterator it(text.begin(), text.end(), re), end; it != end; ++it) std::cout << (*it)[1] << " at " << (*it)[2] << " tld " << (*it)[3] << "; ";
	std::cout << std::regex_replace(text, std::regex("[aeiou]"), "*") << "\n";

	namespace fs = std::filesystem;
	fs::path dir = fs::temp_directory_path() / "ftlc_audit_fs_test";
	fs::remove_all(dir);
	fs::create_directories(dir / "a" / "b");
	{
		std::ofstream out(dir / "a" / "b" / "f.txt");
		out << "line1\nline2 " << 3.25 << "\n";
	}
	std::ifstream in(dir / "a" / "b" / "f.txt");
	std::string line, all;
	while (std::getline(in, line)) all += line + "|";
	int n = 0;
	for (auto& e : fs::recursive_directory_iterator(dir)) n += e.is_regular_file() ? 100 : 1;
	std::cout << all << " " << fs::file_size(dir / "a" / "b" / "f.txt") << " " << n << " " << (dir / "a" / "b" / "f.txt").extension().string() << " " << fs::path("/x/y/../z.tar.gz").lexically_normal().string() << "\n";
	fs::remove_all(dir);
	std::cout << fs::exists(dir) << "\n";
	std::printf("%5.2f|%-6d|%+d|%x|%s|%10.4e|%zu|%lld\n", 3.14159, 42, 7, 48879, "str", 12345.678, sizeof(void*), -1234567890123LL);
}
