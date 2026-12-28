#pragma once
extern "C" int printf(const char*, ...);
struct Cnt { static int made; };
inline int shared_inline = 1;
static int hdr_static = 1;
