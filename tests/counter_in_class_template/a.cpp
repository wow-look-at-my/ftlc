#include "h.h"

int size_in_a(const User& u) { return u.h.size() + peek(u.h) - 1; }
