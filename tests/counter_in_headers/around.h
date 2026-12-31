#pragma once
static constexpr int around = __COUNTER__;
#include "names.h"
static constexpr int after = __COUNTER__ - around;
