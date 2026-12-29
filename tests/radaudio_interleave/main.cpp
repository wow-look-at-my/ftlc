#include "radaudio_decoder.h"
#include <cstdio>
#include <limits>

int main() {
	const float inf = std::numeric_limits<float>::infinity();
	const float a[] = {0, 1, -1, 2, -2, 0.5f, inf, -inf, 1.5f / 32768, 2.5f / 32768};
	const float b[] = {-0.5f, 0.25f, -0.25f, 1 / 32768.0f, -1 / 32768.0f, 32766.4f / 32768, 32767.5f / 32768, 0, -1.5f / 32768, -2.5f / 32768};
	const float c[] = {0, 1, 0, 1, 0, 1, 0, 1, 0, 1};
	const float *in[] = {a, b, c};
	for (unsigned channels = 1; channels <= 3; ++channels) {
		short out[31];
		for (short &x : out) x = 77;
		RadAudioInterleave(out, in, channels, 10);
		for (unsigned i = 0; i <= 10 * channels; ++i) std::printf(i ? " %d" : "%d", out[i]);
		std::puts("");
	}
}
