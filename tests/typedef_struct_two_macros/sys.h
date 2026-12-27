// The units read this header with other macros. The elaborated type specifier names the class before its body.
#ifndef SYS_H
#define SYS_H
#ifdef SYS_LONG
#define SYS_NAME "long"
typedef long sys_int;
#else
#define SYS_NAME "int"
typedef int sys_int;
#endif
#ifdef __cplusplus
extern "C" {
#endif
typedef struct MemRec_* Mem;
typedef void* (*Alloc)(Mem m, long n);
struct MemRec_ {
	void* user;
	Alloc alloc;
	Alloc grow;
};
typedef struct StreamRec_ { Mem mem; long pos; sys_int unit; } StreamRec;
int mem_use(Mem m);
#ifdef __cplusplus
}
#endif
#endif
