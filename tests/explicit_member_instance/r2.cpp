#include "r.h"
int main() { Store s; Arr<int> a{}; Arr<Col> c{}; Arr<AsByte<Col>> b{}; std::printf("%d %d %d %d %d %d\n", s.reg(2, 7), s.reg(3, a), s.reg(4, c), s.reg(5, b), s.handle<Arr<int>>(1).get(), s.handle<int>(1).get()); }
