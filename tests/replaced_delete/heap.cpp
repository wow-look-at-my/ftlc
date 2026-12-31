#include <cstddef>
#include <cstdlib>
#include <new>
int live, wrong;
static void* take(std::size_t n, std::size_t align = 16) {
	auto* p = static_cast<char*>(std::aligned_alloc(align, (n + 2 * align - 1) / align * align)) + align;
	reinterpret_cast<std::size_t*>(p)[-1] = align;
	reinterpret_cast<std::size_t*>(p)[-2] = 0x5afe;
	live++;
	return p;
}
static void give(void* p, std::size_t align = 16) {
	if (!p) return;
	auto* q = static_cast<std::size_t*>(p);
	if (q[-1] != align || q[-2] != 0x5afe) return void(wrong++);
	live--;
	std::free(static_cast<char*>(p) - align);
}
void* operator new(std::size_t n, std::align_val_t a) { return take(n, std::size_t(a)); }
void* operator new[](std::size_t n, std::align_val_t a) { return take(n, std::size_t(a)); }
void operator delete(void* p, std::align_val_t a) noexcept { give(p, std::size_t(a)); }
void operator delete[](void* p, std::align_val_t a) noexcept { give(p, std::size_t(a)); }
void operator delete(void* p, std::size_t, std::align_val_t a) noexcept { give(p, std::size_t(a)); }
void operator delete[](void* p, std::size_t, std::align_val_t a) noexcept { give(p, std::size_t(a)); }
void* operator new(std::size_t n) { return take(n); }
void* operator new[](std::size_t n) { return take(n); }
void operator delete(void* p) noexcept { give(p); }
void operator delete[](void* p) noexcept { give(p); }
void operator delete(void* p, std::size_t) noexcept { give(p); }
void operator delete[](void* p, std::size_t) noexcept { give(p); }
