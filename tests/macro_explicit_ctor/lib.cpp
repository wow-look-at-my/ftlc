#include "str.h"
namespace lib {
int Str::made = 0;
Str::Str(const char* s) : p(s), extra(0) { ++made; }
int Str::kind() const { return 2; }
int Str::n() const { return p[0] + extra; }
int size_of(const Str& s) { return s.n(); }
Str twice(const Str& s) { return s.n() * 2; }
}
int from_lib() { return lib::Pick::of("x") * 10 + lib::size_of("a") + lib::twice(4).n(); }
