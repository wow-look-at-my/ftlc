#pragma once

extern int made;
struct Reg {
	int n;
	explicit Reg(int& count) : n(++count) {}
};
static Reg each_unit_has_one(made);
inline int twice(int n) { return 2 * n; }
