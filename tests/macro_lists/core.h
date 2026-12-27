#pragma once
extern "C" int printf(const char*, ...);
#ifndef BUILD_CHECK
#define BUILD_CHECK 1
#endif
#if BUILD_CHECK
#define check(x) ((x) ? 0 : printf("fail\n"))
#else
#define check(x) 0
#endif
#define UE_API extern
#include "types.inl"
typedef unsigned int uint32;
class FName { public: int Id; FName(int i) : Id(i) {} };
#pragma push_macro("PI")
#undef PI
#define PI 3
inline int pi() { return PI; }
#pragma pop_macro("PI")
template <class T, int N> struct TArr { T d[N]; int num() const { return N; } };
template <class T> struct TTraits { enum { V = 0 }; };
#define DECL_TRAIT(T, X) template <> struct TTraits<T> { enum { V = X }; };
UE_API int GCount;
UE_API int Add(int A, int B = LIMIT);
