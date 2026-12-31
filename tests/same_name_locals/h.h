#pragma once
extern "C" int printf(const char*, ...);
template <class T> int f(T* p) { return *p; }
template <class T> struct Wrap { T t; int get() const { return int(t) + 1; } };
struct Reg { static int& count() { static int n; return n; } Reg() { ++count(); } };
#define DEFINE_REG(N) static Reg reg_##N; namespace { struct N##_Impl { int id() { return sizeof(#N); } }; }
