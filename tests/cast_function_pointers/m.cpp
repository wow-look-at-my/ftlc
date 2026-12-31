#include "f.h"
#include <cstdio>
struct Other { int v; };
enum Size : unsigned char { None };
int main(int argc, char **) {
    int x = argc + 40;
    Other o{x};
    std::printf("%d ", ((int (*)(int, int))pick(argc - 1))(x, 1));
    std::printf("%ld ", ((long (*)(long, long))pick(argc))(x, 1));
    std::printf("%d ", ((bool (*)(void *, int))pick(argc + 1))(&o, x));
    std::printf("%d ", ((bool (*)(Other *, int))pick(argc + 1))(&o, 0));
    std::printf("%d ", ((signed char (*)(unsigned, int))pick(argc + 2))(5, 0));
    std::printf("%d ", ((Size (*)(int, int))pick(argc + 3))(0, 0));
    std::printf("%g ", ((double (*)(double))pick(argc + 4))(x));
    std::printf("%g ", ((float (*)(float))pick(argc + 5))(x));
    ((void (*)(void *))pick(argc + 6))(&x);
    std::printf("%u ", ((unsigned (*)())pick(argc + 7))());
    std::printf("%u ", ((unsigned (*)(int))pick(argc + 8))(1));
    std::printf("%s ", ((char *(*)(void *, int))pick(argc + 9))((void *)"abc", argc));
    std::printf("%s\n", ((const void *(*)(const char *, unsigned))pick(argc + 9))("xyz", 2u) ? "end" : "null");
}
