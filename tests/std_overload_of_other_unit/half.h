#pragma once
#include <cmath>
namespace gte {
struct Half {
	short v;
	Half(float f) : v(short(f * 2)) {}
	operator float() const { return v / 2.0f; }
};
}
namespace std {
inline gte::Half floor(gte::Half x) { return gte::Half(std::floor(float(x)) + 1000); }
inline gte::Half sqrt(gte::Half x) { return gte::Half(std::sqrt(float(x)) + 1000); }
}
