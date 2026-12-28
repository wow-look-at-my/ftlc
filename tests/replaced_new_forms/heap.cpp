#include <cstdio>
#include <cstdlib>
#include <new>
int made[8], freed[8];
static void* take(int k, std::size_t n, std::size_t al = 16) { ++made[k]; return std::aligned_alloc(al, (n + al - 1) / al * al); }
void* operator new(std::size_t n) { return take(0, n); }
void* operator new[](std::size_t n) { return take(1, n); }
void* operator new(std::size_t n, std::align_val_t a) { return take(2, n, std::size_t(a)); }
void* operator new[](std::size_t n, std::align_val_t a) { return take(3, n, std::size_t(a)); }
void* operator new(std::size_t n, const std::nothrow_t&) noexcept { return take(4, n); }
void* operator new[](std::size_t n, const std::nothrow_t&) noexcept { return take(5, n); }
void operator delete(void* p) noexcept { ++freed[0], std::free(p); }
void operator delete(void* p, std::size_t) noexcept { ++freed[0], std::free(p); }
void operator delete[](void* p) noexcept { ++freed[1], std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { ++freed[1], std::free(p); }
void operator delete(void* p, std::align_val_t) noexcept { ++freed[2], std::free(p); }
void operator delete(void* p, std::size_t, std::align_val_t) noexcept { ++freed[2], std::free(p); }
void operator delete[](void* p, std::align_val_t) noexcept { ++freed[3], std::free(p); }
void operator delete[](void* p, std::size_t, std::align_val_t) noexcept { ++freed[3], std::free(p); }
