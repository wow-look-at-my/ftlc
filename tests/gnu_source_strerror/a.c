#define _GNU_SOURCE
#include <string.h>
#include <errno.h>
#include <stdio.h>
int a(void) { char b[64]; char* s = strerror_r(ENOENT, b, sizeof b); return s && s[0] == 'N'; }
