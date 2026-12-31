// Included after UBT's generated Definitions.h.
#pragma once

// ISPC writes native objects, which ftlc cannot link: use the engine's C++ versions of those kernels.
#undef INTEL_ISPC
#define INTEL_ISPC 0
