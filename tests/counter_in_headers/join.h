#pragma once
extern "C" int printf(const char*, ...);
#define JOIN2(a, b) a##b
#define JOIN(a, b) JOIN2(a, b)
#define TEXT2(a) #a
#define TEXT(a) TEXT2(a)
#define COUNTED_TYPE(n, size) \
    struct JOIN(Item_, n) { char v[size]; int read() { return sizeof(v); } }; \
    inline int JOIN(item_, n)() { return JOIN(Item_, n)().read(); }
#define OWN_TYPE(n, size) \
    namespace { struct JOIN(Item_, n) { char v[size]; int read() { return sizeof(v); } }; } \
    static int own_item() { return JOIN(Item_, n)().read(); }
