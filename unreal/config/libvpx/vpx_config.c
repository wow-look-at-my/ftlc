#include "vpx/vpx_codec.h"
static const char* const cfg = "--target=generic-gnu --enable-postproc --enable-multi-res-encoding --enable-temporal-denoising --enable-vp9-temporal-denoising --enable-vp9-postproc --size-limit=16384x16384 --enable-realtime-only --disable-examples --disable-tools --disable-docs --disable-unit-tests --disable-libyuv --enable-vp9-highbitdepth --disable-shared --enable-static";
const char *vpx_codec_build_config(void) {return cfg;}
