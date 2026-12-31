#include "trie.h"
#include "finder.h"
#include "lrm.h"
namespace oo {
Finder* make(const char* p, long n, Set* s) { Scan c; scan_init(&c, s); static Finder f(0); f.v = scan_hash(&c) + n + p[0]; return &f; }
}
