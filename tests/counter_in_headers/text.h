#pragma once
#include "join.h"
static constexpr const char* text = TEXT(__COUNTER__);
static constexpr int digits = JOIN(1, __COUNTER__);
