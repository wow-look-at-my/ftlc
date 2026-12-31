#define FIRST
#include "h.h"
#include <cstdio>
int first(const S* s);
static const S* const all[] = {nullptr, &B, &A, &C};
const S C = {9, nullptr};
int main() { std::printf("%d %d %d %d\n", first(all[1]), all[1]->x, all[2]->next->x, all[1]->next->x); }
