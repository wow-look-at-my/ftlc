// s.h holds Memory_.

#pragma once
// A macro changes a member of Memory in one unit, so each unit has its own Memory and its own Stream.
typedef struct Memory_* Memory;
struct Memory_ { void* user; int release; };
typedef struct Stream_* Stream;
typedef struct Stream_ { int size; Memory memory; } StreamRec;
