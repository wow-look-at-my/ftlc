#include "h.h"
int first(const S* s) { return s == &B ? 1 : 2; }
const S B = {7, &C};
const S A = {5, &B};
