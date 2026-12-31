#include "cls.h"
int N::Man::v = 1;
int Top::v = 1;
void N::init() { Man::v += 10; }
int N::look(Man& m) { return m.w + Man::v; }
void topInit() { Top::v += 5; }
int topGet() { return Top::v; }
