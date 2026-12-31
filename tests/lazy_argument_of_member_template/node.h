#pragma once
extern "C" int printf(const char*, ...);
struct Context { int scale = 10; };
struct Store : Context { int more = 1; };
template <class B> struct Simulation;
using Single = Simulation<Store>;
struct Node {
	template <class T> const T& get(Context& c, const T* r) const { ++c.scale; return *r; }
	template <class T> T get(Context& c, const T& r, int add) const { return T(r * c.scale + add); }
};
template <class B> struct Simulation : B { int step = 3; Simulation(int s) { this->scale = s; } };
struct Eval : Node { int k = 5; int run(Single& s) const; int run_own(Single& s) const; };
