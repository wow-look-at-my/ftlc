#pragma once
extern "C" int printf(const char*, ...);
template <class T> struct Opt { T t; Opt(const T& v) : t(v) {} };
