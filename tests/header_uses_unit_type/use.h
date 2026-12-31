#pragma once
extern "C" int printf(const char*, ...);
static inline int size_all() { return sizeof(Loc) * 10 + sizeof(Num) * 1000 + sizeof(Al) * 100000; }
struct Keep { static int get() { return 5; } };
