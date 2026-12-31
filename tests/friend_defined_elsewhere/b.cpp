#include "p.h"
namespace ue {
int b() { return hash(7) + hash(Q{}); }
struct Keys {
	int k = 5;
	template <class T> static int of(T t) { return hash(t); }
	int all() const { return hash(k) + of(k) + of(P{}); }
};
int c() { return Keys{}.all(); }
}
