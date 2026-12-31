#pragma once
extern "C" int printf(const char*, ...);
extern "C" int zz(void);
static int st; static int bump() { return ++st; }
static int arr[2]; static int arr2[] = {1, 2};
namespace { int q; const int cq = 3; struct P { static int n; int g() { return ++n; } }; int P::n = 5; }
