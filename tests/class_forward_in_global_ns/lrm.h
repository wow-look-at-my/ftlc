#pragma once
extern "C" int printf(const char*, ...);
namespace oo {
struct Set { int n; };
struct Scan { int hash; const Set* set; long off; };
void scan_init(Scan* s, const Set* set);
inline int scan_hash(Scan* s) { return s->hash + s->set->n; }
struct ScanW : public Scan { int win[4]; };
}
