#define SYS_LONG
#define grow sys_grow
#include "sys.h"
int mem_use(Mem m) { return *(char*)m->grow(m, 1); }
int size_b() { return (int)sizeof(StreamRec) + (SYS_NAME[0] == 'l') + (int)sizeof(sys_int); }
