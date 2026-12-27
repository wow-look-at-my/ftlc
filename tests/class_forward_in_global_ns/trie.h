#pragma once
struct Set;
class Finder;
namespace oo {
Finder* make(const char* p, long n = 0, Set* s = nullptr);
}
