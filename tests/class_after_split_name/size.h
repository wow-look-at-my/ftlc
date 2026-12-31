#pragma once
#include "s.h"
// The units share this text. The names in it mean the class of the unit that makes the call.
extern "C" int size_of(Stream s);
inline int size_of_ref(const StreamRec& s) { return s.size; }
