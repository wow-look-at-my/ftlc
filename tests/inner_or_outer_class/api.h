#pragma once
#include "core.h"
namespace ns {
int count(const Node* n, int more = 1);
static inline int plain_size() { return sizeof(Plain); }
template <class T> struct Hold { T* p; Node* n = nullptr; int size() { return sizeof(Plain) + sizeof(T); } };
}
