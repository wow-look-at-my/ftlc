// The part of Epic's header that the replacement source needs.
#pragma once
typedef short S16;
typedef unsigned U32;
#ifdef __cplusplus
extern "C"
#endif
void RadAudioInterleave(S16 *output, float const **inputs, U32 input_count, U32 samples);
