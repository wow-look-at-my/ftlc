#pragma once
#include "opt.h"
#ifdef MORE
inline int more() { return MORE; }
#endif
namespace audio {
enum class Kind : unsigned char { None, Hann = 7 };
struct Set { Kind k = Kind::Hann; int size = OPT; };
int use(const Set& s);
}
