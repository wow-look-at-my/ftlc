#pragma once
extern "C" int printf(const char*, ...);
inline int hash(int v) { return v + 100; }
namespace ue {
class P {
public:
	int v = 1;
	friend int hash(const P& p);
};
class Q {
public:
	int v = 2;
	friend int hash(const Q& q);
};
}
