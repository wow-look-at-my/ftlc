#include "sys.h"
#include <cstdio>
int size_b();
static void* get(Mem m, long n) { return (char*)m->user + n; }
int main() {
	char text[] = "abc";
	MemRec_ r = {text, get, get};
	printf("%d %d %d %s\n", mem_use(&r), (int)sizeof(StreamRec), size_b(), SYS_NAME);
}
