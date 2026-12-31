#include "window.h"
#include "opt.h"
#include "fft.h"
int a();
int b();
int main() { printf("%d %d %d\n", a(), b(), audio::use({}) + use({Kind::Normal})); }
