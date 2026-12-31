#pragma once
extern "C" int printf(const char*, ...);
namespace { struct P { static int n; int g() { static int k; return ++n * 100 + ++k; } }; int P::n = 5; }
namespace oo { namespace { int hv = VAL; int hf() { return ++hv; } } }
