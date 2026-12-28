#include "t.h"
struct Own { int v = 3; static int n; static void* operator new(std::size_t s) { ++n; return ::operator new(s); } static void operator delete(void* p) { n += 10; ::operator delete(p); } };
int Own::n = 0;
int b() {
	Own* o = new Own; delete o;
	void* raw = ::operator new(8); ::operator delete(raw);
	void* wide = ::operator new(64, std::align_val_t(64)); ::operator delete(wide, std::align_val_t(64));
	return Own::n + cycle<Wide>() + cycle<Plain>();
}
