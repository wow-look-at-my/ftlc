#pragma once
#ifndef VAL1
#endif
#ifndef VAL2
#define VAL2 3
#endif
namespace na { typedef struct _S3_2 { int a; } S3_2; static inline int m3_2(S3_2* p) { return p->a + (VAL2 + 2); } }
#define HAS_m3_2 []{ na::S3_2 s{1}; return na::m3_2(&s); }()
