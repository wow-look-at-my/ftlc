// Epic's sources declare this function, but only the prebuilt library has its code.
#include "radaudio_decoder.h"

// A half rounds to the even value, as cvtps2dq does.
static S16 to_s16(float x) {
	x *= 32768.0f;
	if (!(x > -32768.0f)) return -32768;
	if (x >= 32767.0f) return 32767;
	return (S16)__builtin_lrintf(x);
}

void RadAudioInterleave(S16 *output, float const **inputs, U32 input_count, U32 samples) {
	for (U32 c = 0; c < input_count; ++c) {
		float const *in = inputs[c];
		S16 *out = output + c;
		for (U32 i = 0; i < samples; ++i, out += input_count) *out = to_s16(in[i]);
	}
}
