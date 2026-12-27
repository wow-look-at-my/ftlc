#define MODE 3
#include "h.h"
template <> FQ4f FM4f::ToQuat() const { return {a * 10}; }
template <> FQ4d FM4d::ToQuat() const { return {a * 100}; }
