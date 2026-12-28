#pragma once
#include <coroutine>
#include <string>
#include <vector>
// The locals of a coroutine live across its suspend points, in loops and in awaiters with a state of their own.
template <class T>
struct Gen {
	struct promise_type {
		T now{};
		Gen get_return_object() { return Gen{std::coroutine_handle<promise_type>::from_promise(*this)}; }
		std::suspend_always initial_suspend() noexcept { return {}; }
		std::suspend_always final_suspend() noexcept { return {}; }
		std::suspend_always yield_value(T v) { return now = std::move(v), std::suspend_always{}; }
		void return_void() {}
		void unhandled_exception() {}
	};
	std::coroutine_handle<promise_type> h;
	explicit Gen(std::coroutine_handle<promise_type> x) : h(x) {}
	Gen(Gen &&o) noexcept : h(o.h) { o.h = nullptr; }
	~Gen() { if (h) h.destroy(); }
	bool next() { return h.resume(), !h.done(); }
	T &value() { return h.promise().now; }
};
struct Queue {
	std::vector<std::coroutine_handle<>> waits;
	void run() {
		while (!waits.empty()) {
			auto h = waits.front();
			waits.erase(waits.begin());
			h.resume();
		}
	}
};
struct Turn {
	Queue &q;
	int in, seen = 0;
	bool await_ready() { return in % 5 == 0; }
	void await_suspend(std::coroutine_handle<> h) { seen = in * 2, q.waits.push_back(h); }
	int await_resume() { return seen + in; }
};
struct Job {
	struct promise_type {
		Job get_return_object() { return {}; }
		std::suspend_never initial_suspend() noexcept { return {}; }
		std::suspend_never final_suspend() noexcept { return {}; }
		void return_void() {}
		void unhandled_exception() {}
	};
};
Gen<int> squares(int from, int to);
Gen<std::string> words(std::vector<std::string> list, int times);
Job add_up(Queue &q, int from, int n, int &out);
