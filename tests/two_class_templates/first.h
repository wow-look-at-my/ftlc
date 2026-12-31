#pragma once
template <typename E, unsigned N> class Ring {
	E e[N]{};
public:
	int size() const { return N; }
};
