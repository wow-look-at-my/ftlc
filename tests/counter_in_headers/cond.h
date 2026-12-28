#pragma once
#if __COUNTER__ > 11
static constexpr int cond = 1;
#else
static constexpr int cond = 0;
#endif
