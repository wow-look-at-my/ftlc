#pragma once
#include "fwd.h"
template <typename T, typename A> class Ring {
	T t{};
public:
	Ring() = default;
	explicit Ring(int n) : count(n) {}
	bool empty() const { return !count; }
	int count = 0;
};
