#pragma once
extern "C" int printf(const char*, ...);
#define NUMBERED() static constexpr int Base = __COUNTER__; \
    template <int N, class D = void> struct Field { static constexpr int upto = 0; }
#define FIELD_AT(size, C) \
    char JOIN(f, size)[size]; \
    template <class D> struct Field<C - Base, D> { static constexpr int upto = size + Field<C - Base + 1, D>::upto; }
#define FIELD(size) FIELD_AT(size, __COUNTER__)
#define JOIN2(a, b) a##b
#define JOIN(a, b) JOIN2(a, b)
