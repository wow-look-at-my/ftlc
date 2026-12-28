#pragma once
#include <cstdio>
#include <functional>
#include <typeinfo>

struct Base {
    virtual ~Base() {}
    virtual int f(int x) { return x; }
    virtual const char* who() const = 0;
};

template <class T>
struct Holder : Base {
    T t;
    int f(int x) override { return t.g(x) + Base::f(x); }
    const char* who() const override { return T::name(); }
};

template <class T>
struct Left : virtual Base {
    int f(int x) override { return T::k * x; }
};

using Fn = std::function<int(int)>;
using Raw = int (*)(int);
extern Base* made[4];
extern Fn fns[3];
extern Raw raws[2];
void make_a();
void make_b();
inline int all(int x) {
    int s = 0;
    for (Base* b : made)
        if (b) s = s * 10 + b->f(x);
    return s;
}
