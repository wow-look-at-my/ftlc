#include "meta.h"
struct Box { int UI = 6; };
int a() { return UI::width(2) + Box{}.UI + UI::Min; }
