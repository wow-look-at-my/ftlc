#pragma once
extern "C" int printf(const char*, ...);
enum EApp { Yes, No = 4 }; namespace ER { enum Type { Bad = 6 }; } int Lex(ER::Type);
template <class T> struct TB { T v; };
int Lex(EApp e);
template <class T> int Lex(TB<T> b) { return int(b.v); }
static int per = 1;
