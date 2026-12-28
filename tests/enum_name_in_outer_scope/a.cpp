#include "fft.h"
int audio::use(const Set& s) { return int(s.k) * 10 + s.size; }
int a() { return audio::use(audio::Set{audio::Kind::None}); }
