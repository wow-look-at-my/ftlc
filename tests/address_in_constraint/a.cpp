#include "m.h"

struct NoCopy {
	NoCopy() = default;
	NoCopy(const NoCopy&) = delete;
};
int from_a() {
	Map<NoCopy> m;
	Map<int> n;
	n.compact();
	return m.size();
}
