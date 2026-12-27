#pragma once
#include "opt.h"
struct Tok;
struct Extra;
namespace p {
struct Tok { Tok* next = nullptr; int v; Tok(int x) : v(x) {} Tok(const Tok& o) : next(o.next), v(o.v) {} };
struct List { Tok first; Extra* e = nullptr; List(int x) : first(x) {} };
int sum(const List& l, Extra* e);
Opt<Tok> make(int v);
}
