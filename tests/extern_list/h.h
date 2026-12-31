// h.h holds A.

#pragma once
// Macros rename each variable of one extern declaration.
#define A A_64
#define B B_64
#define C C_64
#ifdef FIRST
int first(const struct S* s);
#endif
struct S {
    int x;
    const S* next;
};
extern "C" {
extern const S
    A, B,
    C;
}
