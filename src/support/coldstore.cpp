// MIT License, see LICENSE. Copyright (c) Rysana, Inc.

#include "support/coldstore.h"

#include "support/common.h"
#include "support/parallel.h"

namespace Ftl::Cold {

// A 4-bit tag per word, then the payload of each word in order.
namespace {
// Again: as far from the word before as that one from its own.
enum Tag : u8 { Zero, Same, Near16, Near32, Byte, Self, Low32, Raw, Loc8, Loc16, Again, Step };
struct Dict {
    u64 by_page[256] = {};
    u64 by_half[64] = {};
    static u32 page_slot(u64 v) { return u32(((v >> 16) * 0x9E3779B97F4A7C15ull) >> 56); }
    static u32 half_slot(u64 v) { return u32(((v >> 32) * 0x9E3779B97F4A7C15ull) >> 58); }
    void note(u64 v) { by_page[page_slot(v)] = v, by_half[half_slot(v)] = v; }
};
template <class T> void put(u8*& p, T v) { std::memcpy(p, &v, sizeof v), p += sizeof v; }
template <class T> T take(const u8*& p) {
    T v;
    std::memcpy(&v, p, sizeof v), p += sizeof v;
    return v;
}
// Text has few repeated words. Its form is a row of literal runs and copies of earlier bytes.
constexpr usize copy_min = 4;
usize pack_text(const u8* in, u8* out, usize room, u16* seen) {
    std::fill(seen, seen + 4096, u16(0));
    usize i = 0, from = 0;
    u8 *p = out, *stop = out + room;
    auto length = [&](usize n) {
        for (n -= 15; n >= 255; n -= 255) *p++ = 255;
        *p++ = u8(n);
    };
    auto step = [&](usize copy, usize back) {
        usize lit = i - from;
        if (p + lit + lit / 255 + copy / 255 + 8 > stop) return false;
        *p++ = u8(min<usize>(lit, 15) << 4 | min<usize>(copy, 15));
        if (lit >= 15) length(lit);
        std::memcpy(p, in + from, lit), p += lit;
        put(p, u16(back));
        if (copy >= 15) length(copy);
        return true;
    };
    while (i + 8 <= block_size) {
        u32 v;
        std::memcpy(&v, in + i, 4);
        u16& slot = seen[v * 0x9E3779B1u >> 20];
        usize at = exchange(slot, u16(i));
        if (at >= i || std::memcmp(in + at, in + i, 4) != 0) {
            i += 1 + ((i - from) >> 6);
            continue;
        }
        usize n = 4;
        while (i + n < block_size && in[at + n] == in[i + n]) ++n;
        if (!step(n - copy_min + 1, i - at)) return SIZE_MAX;
        from = i += n;
    }
    i = block_size;
    return step(0, 0) ? usize(p - out) : SIZE_MAX;
}
void unpack_text(const u8* p, u8* out) {
    auto length = [&](usize n) {
        if (n == 15)
            for (u8 more = 255; more == 255; n += more) more = *p++;
        return n;
    };
    for (;;) {
        u8 both = *p++;
        usize lit = length(both >> 4);
        std::memcpy(out, p, lit), p += lit, out += lit;
        usize back = take<u16>(p), copy = length(both & 15);
        if (!copy) return;
        for (copy += copy_min - 1; copy; --copy, ++out) *out = out[-isize(back)];
    }
}
}

usize pack_words(const u64* words, uptr at, u8* out) {
    Dict d;
    // Most groups of words are zero in a heap with many holes: they have one bit and no tags.
    std::fill(out, out + groups / 8, u8(0));
    usize full = 0;
    for (usize g = 0; g < groups; ++g)
        if (std::any_of(words + g * group_words, words + (g + 1) * group_words, [](u64 v) { return v != 0; })) out[g / 8] |= u8(1 << g % 8), ++full;
    u8 *tags = out + groups / 8, *p = tags + full * group_words / 2;
    for (usize i = 0, k = 0; i < block_words; ++i, ++k) {
        if (i % group_words == 0 && !(out[i / group_words / 8] >> i / group_words % 8 & 1)) {
            i += group_words - 1, --k;
            continue;
        }
        u64 v = words[i];
        u8 tag = Zero;
        if (v) {
            u32 slot = Dict::page_slot(v), half = Dict::half_slot(v);
            i64 self = i64(v - (at + 8 * i));
            u64 above = i >= 8 ? words[i - 8] : 0;
            i64 line = i64(u32(v)) - i64(u32(above));
            u32 hi = u32(v >> 32);
            u64 before = i ? words[i - 1] : 0, step = v - before;
            if (i > 1 && step == before - words[i - 2] && v >> 32) tag = Again, d.note(v);
            else if (d.by_page[slot] == v) tag = Same, put(p, u8(slot));
            else if (v < 256) tag = Byte, put(p, u8(v));
            else {
                if (i && hi && (step & 7) == 0 && i64(step) >= -1024 && i64(step) < 1024) tag = Step, put(p, i8(i64(step) >> 3));
                else if ((self & 7) == 0 && self >= -(i64{1} << 18) && self < i64{1} << 18) tag = Self, put(p, i16(self >> 3));
                else if (hi < 256 && line >= -128 && line < 128) tag = Loc8, put(p, i8(line)), put(p, u8(hi));
                else if ((d.by_page[slot] ^ v) >> 16 == 0) tag = Near16, put(p, u8(slot)), put(p, u16(v));
                else if (hi < 65536 && line >= -128 && line < 128) tag = Loc16, put(p, i8(line)), put(p, u16(hi));
                else if (!hi) tag = Low32, put(p, u32(v));
                else if ((d.by_half[half] ^ v) >> 32 == 0) tag = Near32, put(p, u8(half)), put(p, u32(v));
                else tag = Raw, put(p, v);
                d.note(v);
            }
        }
        if (k & 1) tags[k / 2] = u8(tags[k / 2] | tag << 4);
        else tags[k / 2] = tag;
    }
    return usize(p - out);
}

void unpack_words(const u8* in, uptr at, u64* words) {
    Dict d;
    usize full = 0;
    for (usize g = 0; g < groups / 8; ++g) full += usize(std::popcount(in[g]));
    const u8 *tags = in + groups / 8, *p = tags + full * group_words / 2;
    for (usize i = 0, k = 0; i < block_words; ++i, ++k) {
        if (i % group_words == 0 && !(in[i / group_words / 8] >> i / group_words % 8 & 1)) {
            std::fill(words + i, words + i + group_words, u64{0});
            i += group_words - 1, --k;
            continue;
        }
        u8 tag = tags[k / 2] >> (k & 1 ? 4 : 0) & 15;
        u64 v = 0, above = i >= 8 ? words[i - 8] : 0;
        switch (tag) {
            case Zero: words[i] = 0; continue;
            case Same: words[i] = d.by_page[take<u8>(p)]; continue;
            case Byte: words[i] = take<u8>(p); continue;
            case Self: v = u64(i64(at + 8 * i) + i64(take<i16>(p)) * 8); break;
            case Again: v = 2 * words[i - 1] - words[i - 2]; break;
            case Step: v = words[i - 1] + u64(i64(take<i8>(p)) * 8); break;
            case Loc8:
            case Loc16: {
                u32 lo = u32(above) + u32(i32(take<i8>(p)));
                u32 hi = tag == Loc8 ? take<u8>(p) : take<u16>(p);
                v = u64{hi} << 32 | lo;
                break;
            }
            case Near16: {
                u8 slot = take<u8>(p);
                v = (d.by_page[slot] & ~u64{0xFFFF}) | take<u16>(p);
                break;
            }
            case Near32: {
                u8 slot = take<u8>(p);
                v = (d.by_half[slot] >> 32 << 32) | take<u32>(p);
                break;
            }
            case Low32: v = take<u32>(p); break;
            default: v = take<u64>(p); break;
        }
        d.note(v);
        words[i] = v;
    }
}

// The first byte tells the form.
usize pack(const u64* words, uptr at, u8* out) {
    if (std::all_of(words, words + block_words, [](u64 v) { return v == 0; })) return out[0] = 2, 1;
    usize n = pack_words(words, at, out + 1);
    out[0] = 0;
    if (n <= block_size / 2) return n + 1;
    u8* text = out + form_max;
    usize m = pack_text(reinterpret_cast<const u8*>(words), text, min(n, block_size) - 1, reinterpret_cast<u16*>(text + block_size));
    if (m == SIZE_MAX) return n + 1;
    out[0] = 1;
    std::memcpy(out + 1, text, m);
    return m + 1;
}

void unpack(const u8* in, uptr at, u64* words) {
    if (in[0] == 2) std::fill(words, words + block_words, u64{0});
    else if (in[0]) unpack_text(in + 1, reinterpret_cast<u8*>(words));
    else unpack_words(in + 1, at, words);
}
}

#if defined(__linux__) && !defined(FTLC_ASAN_ARENA)
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>

#if defined(__FTLC__)
// FTLC's own allocator: its heap chunks, the reservations of large vectors, and the other large blocks.
extern "C" {
extern __attribute__((weak)) long __ftl_chunk_log[4096];
extern __attribute__((weak)) char* __ftl_reserved[256];
extern __attribute__((weak)) void (*__ftl_reserved_gone)(void*, long);
extern __attribute__((weak)) void (*__ftl_pages_dropped)(void*, long);
extern __attribute__((weak)) void (*__ftl_heap_grew)(long);
extern __attribute__((weak)) int __ftl_big_watch;
__attribute__((weak)) void __ftl_big_each(int (*f)(char*, long));
__attribute__((weak)) void __ftl_heap_retire(void);
}
#endif

namespace Ftl::Cold {
namespace {

constexpr usize chunk_blocks = arena_chunk_size / block_size;
struct SpinLock {
    std::atomic<u32> held{0};
    bool try_lock() { return !held.exchange(1, std::memory_order_acquire); }
    void lock() {
        for (u32 n = 0; !try_lock(); ++n)
            if (n > 64) sched_yield();
    }
    void unlock() { held.store(0, std::memory_order_release); }
};
struct SpinGuard {
    SpinLock& l;
    explicit SpinGuard(SpinLock& x) : l(x) { l.lock(); }
    ~SpinGuard() { l.unlock(); }
    SpinGuard(const SpinGuard&) = delete;
    SpinGuard& operator=(const SpinGuard&) = delete;
};

// The time that the store takes, for the report. The first row is the main thread. The front end uses only that one.
enum Cost : u8 { Waits, Unpacks, Writes, Opens, Reads, Packs, Drops, Moves, Measures, costs };
std::atomic<u64> spent[2][costs];
u64 ticks() {
#if defined(__x86_64__)
    return __builtin_ia32_rdtsc();
#else
    timespec t{};
    clock_gettime(CLOCK_MONOTONIC, &t);
    return u64(t.tv_sec) * 1000000000 + u64(t.tv_nsec);
#endif
}
// The thread that writes the reports.
std::atomic<long> main_thread{0};
bool on_main() {
    static thread_local long tid = 0;
    if (!tid) tid = gettid();
    return tid == main_thread;
}
struct Took {
    Cost c;
    u64 from = ticks();
    explicit Took(Cost x) : c(x) {}
    ~Took() { then(c); }
    void then(Cost x) {
        u64 now = ticks();
        spent[!on_main()][c] += now - from, from = now, c = x;
    }
    Took(const Took&) = delete;
    Took& operator=(const Took&) = delete;
};

// Open: code uses the block. Watched: its pages are here, and the next access faults. Stored: only 'packed' has it.
enum State : u8 { Open, Watched, Stored };
struct Cell;
struct Chunk {
    uptr base = 0;
    bool live = false;
    Kind kind = Kind::Nodes;
    SpinLock lock;
    std::atomic<u64> used{0};
    // With userfaultfd: the kernel reports the missing pages of the chunk.
    bool watched = false;
    u32 packers = 0;
    u8 credit[chunk_blocks] = {};
    u32 gone[chunk_blocks] = {};
    // Where an open block meets one that is not open. Each such place costs the kernel a memory area.
    u32 cuts = 0;
    u8 state[chunk_blocks] = {};
    u32 size[chunk_blocks] = {};
    Cell* packed[chunk_blocks] = {};
    char* at(usize b) const { return reinterpret_cast<char*>(base + b * block_size); }
};

constexpr usize max_chunks = usize{1} << 17;
// The fault handler can hold a lock of the store, and the usual report reads memory that the store holds.
[[noreturn]] void die(const char* what) {
    char text[160];
    int n = std::snprintf(text, sizeof text, "ftlc: error: %s (errno %d)\n", what, errno);
    static_cast<void>(!::write(2, text, usize(n)));
    _exit(1);
}
// The store cannot use malloc: the fault handler can run inside code that holds the allocator's lock.
void* map_pages(usize n) {
    void* p = mmap(nullptr, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (p == MAP_FAILED) die("out of memory");
    return p;
}

void* map_aligned(usize n) {
    char* p = static_cast<char*>(map_pages(2 * n));
    char* at = reinterpret_cast<char*>((reinterpret_cast<uptr>(p) + n - 1) & ~(n - 1));
    if (at > p) munmap(p, usize(at - p));
    munmap(at + n, usize(p + n - at));
    return at;
}
// A packed block is a chain of cells, so a free cell serves a block of any size.
struct Cell {
    static constexpr usize payload = 1024 - sizeof(void*);
    Cell* next;
    u8 bytes[payload];
};
struct Pool {
    static constexpr usize slab = usize{4} << 20;
    SpinLock lock;
    Cell* free = nullptr;
    char *cur = nullptr, *end = nullptr;
    // The first cell of a slab. A slab starts at a multiple of its size.
    struct Head {
        Head* before;
        usize free;
        bool kept, closed;
    };
    Head* slabs = nullptr;
    bool closing = false;
    static Head* head_of(const void* p) { return reinterpret_cast<Head*>(reinterpret_cast<uptr>(p) & ~(slab - 1)); }
    // The caller holds the lock.
    Cell* take() {
        if (free) return std::exchange(free, free->next);
        if (cur == end) {
            cur = static_cast<char*>(map_aligned(slab)), end = cur + slab, mapped += slab;
            slabs = new (cur) Head{slabs, 0, false, false};
            cur += sizeof(Cell);
        }
        return reinterpret_cast<Cell*>(std::exchange(cur, cur + sizeof(Cell)));
    }
    usize used = 0, mapped = 0;
    static usize cells(usize n) { return (n + Cell::payload - 1) / Cell::payload; }
    Cell* put(const u8* p, usize n) {
        Cell *head = nullptr, **to = &head;
        {
            SpinGuard g(lock);
            for (usize left = cells(n); left; --left) {
                *to = take();
                ++used, to = &(*to)->next;
            }
            *to = nullptr;
        }
        for (Cell* c = head; c; c = c->next) {
            usize k = min(n, Cell::payload);
            std::memcpy(c->bytes, p, k), p += k, n -= k;
        }
        return head;
    }
    static void get(const Cell* c, usize n, u8* out) {
        for (; n; c = c->next) {
            usize k = min(n, Cell::payload);
            std::memcpy(out, c->bytes, k), out += k, n -= k;
        }
    }
    void give(Cell* head, usize n) {
        if (!head) return;
        Cell* last = head;
        while (last->next) last = last->next;
        SpinGuard g(lock);
        used -= cells(n);
        if (closing) {
            // A closed slab goes away: no block may get its cells.
            for (Cell* c = head; c;) {
                Cell* next = c->next;
                if (!head_of(c)->closed) c->next = free, free = c;
                c = next;
            }
            return;
        }
        last->next = free, free = head;
        if (used) return;
        while (slabs) munmap(std::exchange(slabs, slabs->before), slab), mapped -= slab;
        cur = end = nullptr, free = nullptr;
    }
    usize waste() const { return mapped > used * sizeof(Cell) ? mapped - used * sizeof(Cell) : 0; }
    // Closes the emptiest slabs, as far as the others have room for their cells. Returns false when there is none.
    bool close_slabs() {
        SpinGuard g(lock);
        if (closing || !slabs) return false;
        for (Head* h = slabs; h; h = h->before) h->free = 0, h->kept = h->closed = false;
        for (Cell* c = free; c; c = c->next) ++head_of(c)->free;
        constexpr usize room = slab / sizeof(Cell) - 1;
        usize have = 0, open = 0, all = 0;
        for (Head* h = slabs; h; h = h->before) ++all;
        // The slab with the end of the pool stays.
        if (cur != end) slabs->kept = true, have = room, ++open, slabs->free += usize(end - cur) / sizeof(Cell);
        for (usize want = used + used / 32 + room / 4; have < want && open < all; have += room, ++open) {
            Head* best = nullptr;
            for (Head* h = slabs; h; h = h->before)
                if (!h->kept && (!best || h->free < best->free)) best = h;
            best->kept = true;
        }
        if (open == all) return false;
        for (Head* h = slabs; h; h = h->before) h->closed = !h->kept;
        Cell** to = &free;
        for (Cell* c = free; c; c = c->next)
            if (!head_of(c)->closed) *to = c, to = &c->next;
        *to = nullptr;
        return closing = true;
    }
    // Moves the cells of a chain out of the closed slabs.
    void move(Cell** link) {
        SpinGuard g(lock);
        for (; *link; link = &(*link)->next) {
            if (!head_of(*link)->closed) continue;
            Cell* c = take();
            *c = **link, *link = c;
        }
    }
    void drop_slabs() {
        SpinGuard g(lock);
        for (Head** link = &slabs; *link;)
            if (Head* h = *link; h->closed) *link = h->before, munmap(h, slab), mapped -= slab;
            else link = &h->before;
        closing = false;
    }
};

struct Store {
    std::atomic<Chunk*>* table = nullptr;
    Chunk** ring = nullptr;
    std::atomic<usize> chunks{0};
    std::atomic<i64> open_bytes{0}, stored{0}, packed{0};
    std::atomic<u64> restores{0}, faults{0}, restores_of[kinds]{};
    std::atomic<i64> cuts{0};
    i64 most_areas = 65530;
    // The store keeps the resident memory of the process below the limit. The budget is its share for open blocks.
    i64 limit = 0;
    std::atomic<i64> budget{0};
    int statm = -1;
    std::atomic<usize> hand{0};
    std::atomic<int> evictors{0};
    // Threads that keep the open blocks below the budget, so that the other threads seldom have to.
    std::atomic<u32> sleeping{0}, calls{0};
    int packers = 0;
    int mem = -1;
    int faults_fd = -1;
    std::atomic<u32> evictions{0};
    bool started = false, off = false, heap = false;
    std::atomic<bool> paused{false};
    u32 since_scan = ~0u >> 1;
    SpinLock adding;
    Pool pools[kinds];
    Pool& pool(const Chunk& c) { return pools[usize(c.kind)]; }
    // A buffer for one block in the handler, whose stack is small.
    struct Buffer { Buffer* next; };
    Buffer* buffers = nullptr;
    SpinLock buffers_lock;
    struct sigaction before{};
};
Store& store() {
    static Store s;
    return s;
}

// The lowest memory limit of the control groups of this process, or 'most'.
i64 group_limit(i64 most) {
    char text[4096];
    int fd = ::open("/proc/self/cgroup", O_RDONLY | O_CLOEXEC);
    if (fd < 0) return most;
    long n = ::read(fd, text, sizeof text);
    ::close(fd);
    // A line is "number:controllers:path". The second version has the number 0 and no controllers.
    for (StringView all(text, usize(max(n, 0l))); !all.empty();) {
        const usize end = min(all.find('\n'), all.size());
        StringView line = all.substr(0, end);
        all.remove_prefix(min(end + 1, all.size()));
        const usize a = line.find(':'), b = a == StringView::npos ? a : line.find(':', a + 1);
        if (b == StringView::npos) continue;
        StringView kind = line.substr(a + 1, b - a - 1), path = line.substr(b + 1);
        if (!kind.empty() && kind != "memory") continue;
        for (;;) {
            while (path.ends_with('/')) path.remove_suffix(1);
            char name[4400], number[32] = {};
            std::snprintf(name, sizeof name, "/sys/fs/cgroup%s%.*s/%s", kind.empty() ? "" : "/memory", int(path.size()), path.data(),
                          kind.empty() ? "memory.max" : "memory.limit_in_bytes");
            if (fd = ::open(name, O_RDONLY | O_CLOEXEC); fd >= 0) {
                // The word "max" is no number.
                if (::read(fd, number, sizeof number - 1) > 0 && number[0] >= '0' && number[0] <= '9')
                    most = min<i64>(most, i64(min<u64>(std::strtoull(number, nullptr, 10), INT64_MAX)));
                ::close(fd);
            }
            if (path.empty()) break;
            path = path.substr(0, path.rfind('/'));
        }
    }
    return most;
}
i64 memory_limit() {
    if (const char* e = std::getenv("FTLC_COLD_MB"); e && *e) return i64(std::strtoll(e, nullptr, 10)) << 20;
    i64 pages = sysconf(_SC_PHYS_PAGES), size = sysconf(_SC_PAGESIZE);
    return max<i64>(pages > 0 && size > 0 ? group_limit(pages * size) / 16 * 11 : 0, i64{1} << 30);
}
// Reads the resident memory and sets the budget from it. Returns false below the limit.
bool measure() {
    Store& s = store();
    Took took(Measures);
    char text[128];
    long n = pread(s.statm, text, sizeof text, 0), at = 0;
    while (at < n && text[at] != ' ') ++at;
    i64 pages = 0;
    for (++at; at < n && text[at] >= '0' && text[at] <= '9'; ++at) pages = pages * 10 + (text[at] - '0');
    i64 room = s.limit - pages * i64(sysconf(_SC_PAGESIZE));
    // A large block counts as open before the program touches it. Its pages come later, so they are no room.
    s.budget = std::clamp(s.open_bytes + room, s.limit / 16, s.limit + s.limit / 8);
    return n > 0 && room < 0;
}

usize table_slot(uptr base) { return usize((base >> 21) * 0x9E3779B97F4A7C15ull >> 46) & (2 * max_chunks - 1); }
Chunk* find_chunk(uptr base) {
    Store& s = store();
    if (!s.table) return nullptr;
    for (usize k = table_slot(base);; k = (k + 1) & (2 * max_chunks - 1)) {
        Chunk* c = s.table[k].load(std::memory_order_acquire);
        if (!c || c->base == base) return c;
    }
}

u8* take_buffer() {
    Store& s = store();
    {
        SpinGuard g(s.buffers_lock);
        if (Store::Buffer* b = s.buffers) {
            s.buffers = b->next;
            return reinterpret_cast<u8*>(b);
        }
    }
    return static_cast<u8*>(map_pages(packed_max));
}
void give_buffer(u8* p) {
    Store& s = store();
    SpinGuard g(s.buffers_lock);
    auto* b = reinterpret_cast<Store::Buffer*>(p);
    b->next = s.buffers, s.buffers = b;
}

bool protect(const Chunk& c, usize b, usize n, int prot) { return mprotect(c.at(b), n * block_size, prot) == 0; }

bool copy_block(const Chunk& c, usize b, u8* words, bool in) {
    // This access goes round the page protection.
    for (usize done = 0; done < block_size;) {
        auto at = static_cast<off_t>(c.base + b * block_size + done);
        long k = in ? pread(store().mem, words + done, block_size - done, at) : pwrite(store().mem, words + done, block_size - done, at);
        if (k <= 0) return false;
        done += usize(k);
    }
    return true;
}

// userfaultfd tells the program about an access to a missing page. In a watched chunk only a stored block has missing
// pages. The numbers are those of linux/userfaultfd.h.
namespace Uffd {
struct Range { u64 start, len; };
struct Api { u64 api, features, ioctls; };
struct Register { Range range; u64 mode, ioctls; };
struct Copy { u64 dst, src, len, mode; i64 copied; };
struct Zero { Range range; u64 mode; i64 zeroed; };
struct Protect { Range range; u64 mode; };
constexpr unsigned long api = 0xC018AA3F, watch = 0xC020AA00, unwatch = 0x8010AA01, copy = 0xC028AA03, zero = 0xC020AA04, protect = 0xC018AA06;
constexpr u64 version = 0xAA, feature_protect = 1, feature_signal = 1 << 7, mode_missing = 1, mode_protect = 2;
// The kernel can copy, zero and protect in the range.
constexpr u64 needed = 1 << 3 | 1 << 4 | 1 << 6;
constexpr usize page = 4096;
#if defined(__aarch64__)
constexpr long number = 282;
#else
constexpr long number = 323;
#endif
bool call(unsigned long what, void* with) { return ioctl(store().faults_fd, what, with) == 0; }
}
// Gives each missing page of the range the zero page of the system. That takes no memory.
void fill_missing(uptr at, uptr end) {
    while (at < end) {
        Uffd::Zero z{{at, end - at}, 0, 0};
        if (Uffd::call(Uffd::zero, &z)) return;
        if (z.zeroed > 0) at += uptr(z.zeroed);
        else if (z.zeroed == -EEXIST) at += Uffd::page;
        else if (z.zeroed != -EAGAIN) die("internal: the cold store cannot fill a page");
    }
}
bool watch_chunk(Chunk& c) {
    if (c.watched) return true;
    Uffd::Register r{{c.base, arena_chunk_size}, Uffd::mode_missing | Uffd::mode_protect, 0};
    if (!Uffd::call(Uffd::watch, &r)) return false;
    fill_missing(c.base, c.base + arena_chunk_size);
    return c.watched = true;
}
void unwatch_chunk(Chunk& c) {
    if (!std::exchange(c.watched, false)) return;
    Uffd::Range r{c.base, arena_chunk_size};
    if (!Uffd::call(Uffd::unwatch, &r)) die("internal: the cold store cannot let a chunk go");
}
bool stop_writes(const Chunk& c, usize b, usize n, bool on) {
    Uffd::Protect p{{reinterpret_cast<uptr>(c.at(b)), n * block_size}, on};
    while (!Uffd::call(Uffd::protect, &p))
        if (errno != EAGAIN) return false;
    return true;
}
bool can_watch() {
    Store& s = store();
    if (const char* e = std::getenv("FTLC_COLD_UFFD"); (e && *e == '0') || sysconf(_SC_PAGESIZE) != long(Uffd::page)) return false;
    // The asks for the faults of the program only. The system allows that to each user.
    s.faults_fd = int(syscall(Uffd::number, O_CLOEXEC | 1));
    if (s.faults_fd < 0) return false;
    void* page = map_pages(Uffd::page);
    Uffd::Api a{Uffd::version, Uffd::feature_protect | Uffd::feature_signal, 0};
    Uffd::Register r{{reinterpret_cast<uptr>(page), Uffd::page}, Uffd::mode_missing | Uffd::mode_protect, 0};
    bool ok = Uffd::call(Uffd::api, &a) && Uffd::call(Uffd::watch, &r) && (r.ioctls & Uffd::needed) == Uffd::needed;
    munmap(page, Uffd::page);
    if (!ok) ::close(std::exchange(s.faults_fd, -1));
    return ok;
}

// The chunk that this thread packs. The allocator can drop a page at that moment, and the packer then reads zero.
thread_local Chunk* packs_now = nullptr;
// The block stays where it is, whatever a packer does with it. The caller holds the lock.
void keep_open(Chunk& c, usize b) {
    c.state[b] = Open, c.credit[b] = max(c.credit[b], u8(1));
    if (!stop_writes(c, b, 1, false)) die("internal: the cold store cannot open a block");
}
// Packs the open blocks from b to e. The caller holds the lock. It is free during the packing: other threads can read the
// blocks, and the first write to one takes it back.
void store_run(Chunk& c, usize b, usize e) {
    Store& s = store();
    if (b == e || !watch_chunk(c)) return;
    Took took(Drops);
    if (!stop_writes(c, b, e - b, true)) return;
    std::fill(c.state + b, c.state + e, u8(Watched));
    ++c.packers;
    c.lock.unlock();
    took.then(Packs);
    // The forms wait here, one after the other: a cell outside of a chunk would get lost when the pool moves its cells.
    static thread_local u8* forms = nullptr;
    if (!forms) forms = static_cast<u8*>(map_pages(chunk_blocks * (form_max + 1) + packed_max));
    u32 at[chunk_blocks + 1] = {};
    packs_now = &c;
    for (usize k = b; k < e; ++k)
        at[k + 1] = at[k] + (c.state[k] == Watched ? u32(pack(reinterpret_cast<const u64*>(c.at(k)), c.base + k * block_size, forms + at[k])) : 0);
    packs_now = nullptr;
    took.then(Drops);
    c.lock.lock();
    --c.packers;
    for (usize k = b, to; k < e; k = to + 1) {
        for (to = k; to < e && c.live && c.state[to] == Watched; ++to) {
            const u8* form = forms + at[to];
            if (verify_memo_on) [[unlikely]] {
                u8* back = take_buffer();
                unpack(form, c.base + to * block_size, reinterpret_cast<u64*>(back));
                if (std::memcmp(back, c.at(to), block_size) != 0) die("internal: the cold store packed a block wrong");
                give_buffer(back);
            }
            const bool zero = form[0] == 2;
            c.size[to] = zero ? 0 : at[to + 1] - at[to], c.packed[to] = zero ? nullptr : s.pool(c).put(form, c.size[to]);
            c.state[to] = Stored;
            s.packed += i64(c.size[to]);
        }
        const usize n = to - k;
        if (!n) continue;
        madvise(c.at(k), n * block_size, MADV_DONTNEED);
        std::fill(c.gone + k, c.gone + to, s.evictions.fetch_add(u32(n), std::memory_order_relaxed));
        s.open_bytes -= i64(n * block_size), s.stored += i64(n * block_size);
    }
}
bool visit_watched(Chunk& c) {
    bool any = false;
    for (usize b = 0, e; c.live && b < chunk_blocks; b = e + 1) {
        for (e = b; e < chunk_blocks && c.state[e] == Open && !c.credit[e];) ++e;
        const bool pays = e < chunk_blocks && c.state[e] == Open;
        any |= pays || e > b;
        store_run(c, b, e);
        if (pays && c.credit[e]) --c.credit[e];
    }
    return any;
}
// The caller holds the lock.
void restore_watched(Chunk& c, usize b) {
    Store& s = store();
    if (c.packed[b]) {
        Took took(Unpacks);
        u8 *words = take_buffer(), *form = take_buffer();
        Pool::get(c.packed[b], c.size[b], form);
        unpack(form, c.base + b * block_size, reinterpret_cast<u64*>(words));
        took.then(Writes);
        for (usize done = 0; done < block_size;) {
            Uffd::Copy x{reinterpret_cast<uptr>(c.at(b)) + done, reinterpret_cast<uptr>(words) + done, block_size - done, 0, 0};
            if (Uffd::call(Uffd::copy, &x)) break;
            if (x.copied > 0) done += usize(x.copied);
            else if (x.copied != -EAGAIN) die("internal: the cold store cannot restore a block");
        }
        give_buffer(form), give_buffer(words);
        s.pool(c).give(c.packed[b], c.size[b]);
    } else fill_missing(reinterpret_cast<uptr>(c.at(b)), reinterpret_cast<uptr>(c.at(b + 1)));
    // A block that comes back soon stays longer the next time.
    const i64 away = i64(s.evictions.load(std::memory_order_relaxed) - c.gone[b]) * i64(block_size);
    c.credit[b] = u8(away < s.open_bytes ? min(c.credit[b] * 2 + 1, 7) : 1);
    s.open_bytes += i64(block_size), s.stored -= i64(block_size), s.packed -= i64(c.size[b]);
    c.packed[b] = nullptr, c.size[b] = 0, c.state[b] = Open;
    ++s.restores, ++s.restores_of[usize(c.kind)];
}

void store_block(Chunk& c, usize b) {
    Store& s = store();
    if (s.faults_fd >= 0) return store_run(c, b, b + 1);
    // No thread can use the block now: one that tries waits for the lock of the chunk.
    if (c.state[b] == Open && !protect(c, b, 1, PROT_NONE)) return;
    c.state[b] = Watched;
    Took took(Reads);
    u8 *words = take_buffer(), *out = take_buffer();
    // A block of zeros needs no cells.
    bool zero = false;
    Cell* keep = nullptr;
    usize n = 0;
    if (copy_block(c, b, words, true)) {
        const u64* w = reinterpret_cast<const u64*>(words);
        zero = std::all_of(w, w + block_size / 8, [](u64 v) { return v == 0; });
        if (!zero) {
            took.then(Packs);
            n = pack(w, c.base + b * block_size, out);
            if (verify_memo_on) [[unlikely]] {
                u8* back = take_buffer();
                unpack(out, c.base + b * block_size, reinterpret_cast<u64*>(back));
                if (std::memcmp(back, words, block_size) != 0) die("internal: the cold store packed a block wrong");
                give_buffer(back);
            }
            keep = s.pool(c).put(out, n);
        }
    }
    give_buffer(words), give_buffer(out);
    if (!keep && !zero) return;
    took.then(Drops);
    madvise(c.at(b), block_size, MADV_DONTNEED);
    c.packed[b] = keep, c.size[b] = u32(n), c.state[b] = Stored;
    s.open_bytes -= i64(block_size), s.stored += i64(block_size), s.packed += i64(n);
}

// One instruction can need several blocks, and each faults on its own.
constexpr u64 recent_faults = 64;
bool just_used(const Chunk& c) { return c.used && store().faults - c.used < recent_faults; }

// The caller holds the chunk's lock.
void count_cuts(Chunk& c) {
    if (store().faults_fd >= 0) return;
    u32 n = 0;
    for (usize b = 1; c.live && b < chunk_blocks; ++b) n += (c.state[b] == Open) != (c.state[b - 1] == Open);
    store().cuts += i64(n) - i64(std::exchange(c.cuts, n));
}

// Returns false for a chunk that has nothing to store.
bool visit(Chunk& c) {
    if (just_used(c) || !c.lock.try_lock()) return false;
    bool any = false;
    if (c.live && store().faults_fd >= 0) any = visit_watched(c);
    else if (c.live) {
        for (usize b = 0; b < chunk_blocks; ++b)
            if (c.state[b] == Watched) store_block(c, b), any = true;
            else if (c.state[b] == Open) {
                usize e = b;
                while (e < chunk_blocks && c.state[e] == Open) ++e;
                Took took(Drops);
                if (protect(c, b, e - b, PROT_NONE)) std::fill(c.state + b, c.state + e, u8(Watched));
                b = e - 1, any = true;
            }
    }
    count_cuts(c);
    c.lock.unlock();
    return any;
}

// Blocks that come back leave holes in a pool. This moves the cells together and gives the empty slabs back.
void compact(Kind kind) {
    Store& s = store();
    Pool& p = s.pools[usize(kind)];
    Took took(Moves);
    if (!p.close_slabs()) return;
    for (usize k = 0; k < s.chunks.load(std::memory_order_acquire); ++k) {
        Chunk& c = *s.ring[k];
        SpinGuard g(c.lock);
        for (usize b = 0; c.live && c.kind == kind && b < chunk_blocks; ++b)
            if (c.state[b] == Stored) p.move(&c.packed[b]);
    }
    p.drop_slabs();
}

// The hand goes round the chunks. A block that no code used since the last visit goes to the store.
void evict(i64 goal, usize steps) {
    Store& s = store();
    if (s.paused) return;
    // Several threads can restore blocks faster than one of them stores blocks. Far above the budget all of them help.
    bool alone = s.evictors.fetch_add(1) == 0;
    if (s.paused || (!alone && s.open_bytes <= s.budget + min(s.budget / 8, s.limit / 32))) return void(s.evictors.fetch_sub(1));
    usize n = s.chunks.load(std::memory_order_acquire);
    bool threads = steps > 64 && !in_parallel_job() && jobs() > 1;
    // Most chunks of a large program are stored already. A visit to one of them makes no room, so it is no step.
    usize visits = steps > n / 32 ? 2 * n : 32 * steps;
    for (steps = min(steps, visits); steps && visits && s.open_bytes > goal;) {
        usize k = threads ? min<usize>(steps, 32) : 1, from = s.hand.fetch_add(k, std::memory_order_relaxed);
        if (!threads) {
            steps -= visit(*s.ring[from % n]), --visits;
            continue;
        }
        steps -= k;
        std::atomic<usize> next{0};
        run_on_workers(usize(min(jobs(), 8)) - 1, [&] {
            for (usize j; (j = next.fetch_add(1, std::memory_order_relaxed)) < k;) visit(*s.ring[(from + j) % n]);
        });
    }
    for (usize k = 0; alone && k < kinds; ++k)
        if (usize w = s.pools[k].waste(); w > 8 * Pool::slab && w > s.pools[k].mapped / 4) compact(Kind(k));
    s.evictors.fetch_sub(1);
}

// The packers stop this far below the budget, and they start again at half of it.
i64 headroom() { return store().limit / 64; }
void* packer(void*) {
    Store& s = store();
    for (;;) {
        const u32 call = s.calls;
        if (!s.paused && s.open_bytes > s.budget - headroom()) {
            s.evictors.fetch_add(1);
            const usize n = s.chunks.load(std::memory_order_acquire);
            for (usize visits = 2 * n; visits-- && !s.paused && s.open_bytes > s.budget - headroom();)
                visit(*s.ring[s.hand.fetch_add(1, std::memory_order_relaxed) % n]);
            s.evictors.fetch_sub(1);
            measure();
        }
        s.sleeping.fetch_add(1);
        syscall(SYS_futex, reinterpret_cast<u32*>(&s.calls), 0 /* FUTEX_WAIT */ | 128, call, nullptr, nullptr, 0);
        s.sleeping.fetch_sub(1);
    }
}
void call_packers() {
    Store& s = store();
    if (!s.packers || !s.sleeping || s.paused || s.open_bytes <= s.budget - headroom() / 2) return;
    s.calls.fetch_add(1);
    syscall(SYS_futex, reinterpret_cast<u32*>(&s.calls), 1 /* FUTEX_WAKE */ | 128, 1, nullptr, nullptr, 0);
}
void start_packers() {
    Store& s = store();
    for (int k = min(jobs(), 8) - 1; k > 0; --k) {
        pthread_t t;
        pthread_attr_t a;
        pthread_attr_init(&a);
        pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
        s.packers += pthread_create(&t, &a, packer, nullptr) == 0;
        pthread_attr_destroy(&a);
    }
}

// The caller holds the chunk's lock.
void restore_stored(Chunk& c, usize b) {
    Store& s = store();
    if (s.faults_fd >= 0) return restore_watched(c, b);
    if (c.packed[b]) {
        Took took(Unpacks);
        u8 *words = take_buffer(), *form = take_buffer();
        Pool::get(c.packed[b], c.size[b], form);
        unpack(form, c.base + b * block_size, reinterpret_cast<u64*>(words));
        give_buffer(form);
        // No other thread sees a part of the block: the page is still protected.
        took.then(Writes);
        if (!copy_block(c, b, words, false)) die("internal: the cold store cannot restore a block");
        give_buffer(words);
        s.pool(c).give(c.packed[b], c.size[b]);
    }
    s.open_bytes += i64(block_size), s.stored -= i64(block_size), s.packed -= i64(c.size[b]);
    c.packed[b] = nullptr;
    c.state[b] = Watched;
    ++s.restores, ++s.restores_of[usize(c.kind)];
}

void scan();
bool restore(uptr addr) {
    Store& s = store();
    Chunk* c = find_chunk(addr & ~uptr(arena_chunk_size - 1));
    if (!c) return false;
    usize b = (addr - c->base) / block_size;
    bool was_stored = false;
    if (s.faults_fd >= 0) {
        const uptr page = addr & ~uptr(Uffd::page - 1);
        if (c == packs_now) return fill_missing(page, page + Uffd::page), true;
        Took took(Waits);
        SpinGuard g(c->lock);
        if (!c->live || !c->watched) return false;
        took.then(Opens);
        // The block is open when another thread was first.
        if (c->state[b] == Stored) was_stored = true, restore_watched(*c, b);
        else if (c->state[b] == Watched) keep_open(*c, b);
        c->used = ++s.faults;
    } else {
        Took took(Waits);
        SpinGuard g(c->lock);
        took.then(Opens);
        if (!c->live) return false;
        if (c->state[b] != Open) {
            // The kernel has a limit for memory areas. Near it a fault opens the neighbours too, which joins areas.
            i64 room = s.most_areas - i64(s.chunks.load(std::memory_order_relaxed)) - 4096;
            usize wide = s.cuts > room / 8 * 7 ? chunk_blocks : s.cuts > room / 2 ? 8 : 1;
            bool unpack = s.cuts > room / 4 * 3;
            for (;; wide = chunk_blocks, unpack = true) {
                usize from = b / wide * wide, to = from + wide;
                if (c->state[b] == Stored) was_stored = true, restore_stored(*c, b);
                if (unpack) {
                    for (usize k = from; k < to; ++k)
                        if (c->state[k] == Stored) was_stored = true, restore_stored(*c, k);
                } else {
                    const usize low = from, high = to;
                    for (from = b; from > low && c->state[from - 1] != Stored;) --from;
                    for (to = b + 1; to < high && c->state[to] != Stored;) ++to;
                }
                if (protect(*c, from, to - from, PROT_READ | PROT_WRITE)) {
                    std::fill(c->state + from, c->state + to, u8(Open));
                    break;
                }
                if (unpack && wide == chunk_blocks) die("out of memory: too many memory areas (vm.max_map_count)");
            }
            c->used = ++s.faults;
            count_cuts(*c);
        }
    }
    if (was_stored && s.restores % 16 == 0) measure();
    // The heap can grow without a new arena.
    if (was_stored && s.heap && s.restores % 4096 == 0 && s.adding.try_lock()) scan(), s.adding.unlock();
    if (was_stored) call_packers();
    // The limit holds: far above the budget a thread makes room before it goes on.
    if (i64 over = s.open_bytes - s.budget; was_stored && over > 0) evict(s.budget, over > s.limit / 32 ? 64 : 4);
    return true;
}

void on_fault(int sig, siginfo_t* info, void* context) {
    int saved = errno;
    if (restore(reinterpret_cast<uptr>(info->si_addr))) {
        errno = saved;
        return;
    }
    static_cast<void>(context);
    // Not a stored block: the access faults again, and the earlier handler gets it.
    sigaction(sig, &store().before, nullptr);
}

// The program gave these pages back to the system. A block that the store holds becomes zero too.
void clear(void* p, long n) {
    Store& s = store();
    uptr at = (reinterpret_cast<uptr>(p) + block_size - 1) & ~uptr(block_size - 1), end = reinterpret_cast<uptr>(p) + usize(n);
    // A watched chunk has no missing page in an open block.
    if (s.faults_fd >= 0)
        for (uptr from = reinterpret_cast<uptr>(p), to; from < end; from = to) {
            to = min(end, (from & ~uptr(block_size - 1)) + block_size);
            Chunk* c = find_chunk(from & ~uptr(arena_chunk_size - 1));
            if (!c) continue;
            SpinGuard g(c->lock);
            const usize b = (from - c->base) / block_size;
            if (!c->live || !c->watched || c->state[b] == Stored) continue;
            if (c->state[b] == Watched) keep_open(*c, b);
            fill_missing(from, to);
        }
    for (; at + block_size <= end; at += block_size) {
        Chunk* c = find_chunk(at & ~uptr(arena_chunk_size - 1));
        if (!c) continue;
        SpinGuard g(c->lock);
        usize b = (at - c->base) / block_size;
        if (!c->live || c->state[b] != Stored || !c->packed[b]) continue;
        s.pool(*c).give(c->packed[b], c->size[b]);
        s.packed -= i64(c->size[b]);
        c->packed[b] = nullptr, c->size[b] = 0;
    }
}
// The heap has a new chunk or large block. This runs inside malloc: it cannot allocate or ask other threads for help.
std::atomic<long> largest_block{0};
void grew(long size) {
    // The last one before the system stops the program is the one of interest.
    if (size >= 128 << 20 && reports()) {
        char line[64];
        int n = std::snprintf(line, sizeof line, "BLOCK of %ld MB\n", size >> 20);
        (void)!::write(2, line, usize(n));
    }
    for (long old = largest_block; size > old && !largest_block.compare_exchange_weak(old, size);) {}
    Store& s = store();
    if (!s.heap || s.paused) return;
    if (s.adding.try_lock()) scan(), s.adding.unlock();
    measure();
    // The program fills a large block soon after this. Its pages make no fault that the store sees.
    const i64 goal = max(s.budget - s.limit / 64 - (size >= 16 << 20 ? i64(size) : 0), s.limit / 16);
    for (usize n = s.chunks.load() / 32 + 1; n-- && s.open_bytes > goal;) evict(goal, 64);
}
bool start() {
    Store& s = store();
    if (const char* e = std::getenv("FTLC_COLD_AREAS")) s.most_areas = std::atoll(e);
    else if (int fd = ::open("/proc/sys/vm/max_map_count", O_RDONLY | O_CLOEXEC); fd >= 0) {
        char text[32] = {};
        if (pread(fd, text, sizeof text - 1, 0) > 0) s.most_areas = std::max(std::atoll(text), 8192ll);
        ::close(fd);
    }
    s.mem = ::open("/proc/self/mem", O_RDWR | O_CLOEXEC);
    if (s.mem < 0) return false;
    // A system can forbid a write to a protected page.
    auto* probe = static_cast<char*>(map_pages(4096));
    *probe = 1;
    u64 v = 7;
    bool ok = mprotect(probe, 4096, PROT_NONE) == 0
        && pwrite(s.mem, &v, sizeof v, static_cast<off_t>(reinterpret_cast<uptr>(probe))) == long(sizeof v)
        && mprotect(probe, 4096, PROT_READ) == 0 && *reinterpret_cast<u64*>(probe) == v;
    munmap(probe, 4096);
    if (!ok) {
        ::close(s.mem);
        return false;
    }
    prepare();
#if defined(__FTLC__)
    if (&__ftl_pages_dropped) __ftl_pages_dropped = clear;
    if (&__ftl_heap_grew) __ftl_heap_grew = grew;
    if (&__ftl_reserved_gone)
        __ftl_reserved_gone = [](void* p, long n) {
            for (uptr at = reinterpret_cast<uptr>(p), end = at + usize(n); at < end; at += arena_chunk_size) remove(reinterpret_cast<void*>(at));
        };
#endif
    struct sigaction sa{};
    sa.sa_sigaction = on_fault;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_NODEFER;
    return sigaction(can_watch() ? SIGBUS : SIGSEGV, &sa, &s.before) == 0;
}

// The caller holds 'adding'.
bool enroll(uptr base, Kind kind, const u8* state) {
    Store& s = store();
    Chunk* c = find_chunk(base);
    if (!c) {
        usize n = s.chunks.load(std::memory_order_relaxed);
        if (n == max_chunks) return false;
        static Chunk* spare = nullptr;
        static usize left = 0;
        if (!left) spare = static_cast<Chunk*>(map_pages(256 * sizeof(Chunk))), left = 256;
        c = new (spare++) Chunk;
        --left;
        c->base = base;
        usize k = table_slot(base);
        while (s.table[k].load(std::memory_order_relaxed)) k = (k + 1) & (2 * max_chunks - 1);
        s.table[k].store(c, std::memory_order_release);
        s.ring[n] = c;
        s.chunks.store(n + 1, std::memory_order_release);
    }
    SpinGuard g(c->lock);
    c->kind = kind;
    std::copy(state, state + chunk_blocks, c->state);
    s.open_bytes += i64(std::count(state, state + chunk_blocks, u8(Open)) * block_size);
    c->live = true, c->watched = false;
    std::fill(c->credit, c->credit + chunk_blocks, u8(1));
    count_cuts(*c);
    return true;
}

// The allocator never unmaps a heap chunk, and it never assumes that a used block is zero. Calls f with the base of
// each piece until f returns false.
void each_heap_piece(auto f) {
#if defined(__FTLC__)
    if (!&__ftl_chunk_log) return;
    constexpr usize piece = usize{4} << 20;
    for (long& chunk : __ftl_chunk_log) {
        uptr at = uptr(__atomic_load_n(&chunk, __ATOMIC_ACQUIRE)), end = (at & ~(piece - 1)) + (at & (piece - 1)) * piece;
        for (at &= ~(piece - 1); at < end; at += arena_chunk_size)
            if (!f(at)) return;
    }
#else
    static_cast<void>(f);
#endif
}
// A large vector has a reservation that it fills from the start, and it stays there until it goes away.
void scan_vectors() {
#if defined(__FTLC__)
    if (!&__ftl_reserved) return;
    for (char* v : __ftl_reserved)
        for (uptr at = reinterpret_cast<uptr>(v); at; at += arena_chunk_size) {
            if (const Chunk* c = find_chunk(at); c && c->live) continue;
            unsigned char in[arena_chunk_size / 4096];
            if (mincore(reinterpret_cast<void*>(at), arena_chunk_size, in) != 0 || none_of(in, [](unsigned char x) { return x & 1; })) break;
            u8 state[chunk_blocks] = {};
            if (!enroll(at, Kind::Heap, state)) return;
        }
#endif
}
void scan_big_blocks() {
#if defined(__FTLC__)
    if (!&__ftl_big_each) return;
    __ftl_big_each([](char* h, long pieces) {
        for (uptr at = reinterpret_cast<uptr>(h); pieces--; at += arena_chunk_size) {
            if (const Chunk* c = find_chunk(at); c && c->live) continue;
            u8 state[chunk_blocks] = {};
            if (!enroll(at, Kind::Heap, state)) return 0;
        }
        return 1;
    });
#endif
}
void scan_heap() {
    each_heap_piece([](uptr base) {
        if (const Chunk* c = find_chunk(base); c && c->live) return true;
        u8 state[chunk_blocks] = {};
        return enroll(base, Kind::Heap, state);
    });
}
// The caller holds the lock 'adding'.
void scan() {
    store().since_scan = 0;
    scan_heap(), scan_vectors(), scan_big_blocks();
}
}

void retire_heap() {
#if defined(__FTLC__)
    if (&__ftl_heap_retire) __ftl_heap_retire();
#endif
}
void trim_heap() {
#if defined(__FTLC__)
    if (!&__ftl_heap_retire) return;
    __ftl_heap_retire();
#endif
    each_heap_piece([](uptr base) {
        constexpr usize page = 4096;
        Chunk* c = store().table ? find_chunk(base) : nullptr;
        if (c) c->lock.lock();
        auto zero = [&](usize k) {
            // A packed block stays packed: the look at it restores it.
            if (c && c->live && c->state[k / block_size] != Open) return false;
            const u64* w = reinterpret_cast<const u64*>(base + k);
            return std::all_of(w, w + page / 8, [](u64 v) { return v == 0; });
        };
        for (usize at = 0, end; at < arena_chunk_size; at = end + page) {
            for (end = at; end < arena_chunk_size && zero(end);) end += page;
            if (end == at) continue;
            madvise(reinterpret_cast<void*>(base + at), end - at, MADV_DONTNEED);
            if (c && c->watched) fill_missing(base + at, base + end);
        }
        if (c) c->lock.unlock();
        return true;
    });
}

void add(void* chunk, Kind kind) {
    Store& s = store();
    auto base = reinterpret_cast<uptr>(chunk);
    {
        SpinGuard g(s.adding);
        if (s.off) return;
        if (!s.table) {
            s.table = static_cast<std::atomic<Chunk*>*>(map_pages(2 * max_chunks * sizeof(void*)));
            s.ring = static_cast<Chunk**>(map_pages(max_chunks * sizeof(void*)));
            s.limit = memory_limit();
            s.statm = ::open("/proc/self/statm", O_RDONLY | O_CLOEXEC);
        }
        if (const Chunk* c = find_chunk(base); c && c->live) return;
        u8 state[chunk_blocks] = {};
        if (!enroll(base, kind, state)) return;
        if (s.started && s.heap && ++s.since_scan >= 32) scan();
        if (!measure()) return;
        if (!s.started) {
            s.started = true;
            if (!start()) {
                s.off = true;
                return;
            }
        }
    }
    static const bool made = (start_packers(), true);
    static_cast<void>(made);
    call_packers();
    evict(s.budget, SIZE_MAX);
}

static void remove_chunk(void* chunk, bool keep) {
    Store& s = store();
    Chunk* c = find_chunk(reinterpret_cast<uptr>(chunk));
    if (!c) return;
    SpinGuard g(c->lock);
    // The memory can go away after this.
    while (c->packers) c->lock.unlock(), sched_yield(), c->lock.lock();
    if (!c->live) return;
    for (usize b = 0; keep && b < chunk_blocks; ++b)
        if (c->state[b] == Stored) restore_stored(*c, b);
    c->live = false;
    count_cuts(*c);
    for (usize b = 0; b < chunk_blocks; ++b) {
        if (c->state[b] != Stored) {
            s.open_bytes -= i64(block_size);
            continue;
        }
        s.pool(*c).give(c->packed[b], c->size[b]);
        s.stored -= i64(block_size), s.packed -= i64(c->size[b]);
        c->packed[b] = nullptr;
    }
    unwatch_chunk(*c);
}

void remove(void* chunk) { remove_chunk(chunk, false); }

// Makes room for buffers of so many bytes, and then ends the packing.
void end_packing(usize bytes) {
    Store& s = store();
    if (s.started && !s.paused) {
        measure();
        const i64 goal = max(s.budget - i64(bytes), s.limit / 16);
        for (int k = 0; k < 8 && s.open_bytes > goal; ++k) evict(goal, SIZE_MAX);
    }
    watch_heap(false);
}

void prepare() {
    prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0);
#if defined(__FTLC__)
    if (&__ftl_big_watch) __ftl_big_watch = 1;
#endif
}
void watch_heap(bool on) {
    Store& s = store();
    s.heap = on, s.paused = !on;
    // Another thread can still be inside evict().
    while (!on && s.evictors.load()) sched_yield();
}

void use(const void* p, usize bytes) {
    const auto* c = static_cast<const volatile char*>(p);
    for (usize k = 0; k < bytes; k += 4096) static_cast<void>(c[k]);
    if (bytes) static_cast<void>(c[bytes - 1]);
}

void add_range(const void* p, usize bytes, Kind kind) {
    uptr at = reinterpret_cast<uptr>(p), end = (at + bytes) & ~uptr(arena_chunk_size - 1);
    for (at = (at + arena_chunk_size - 1) & ~uptr(arena_chunk_size - 1); at < end; at += arena_chunk_size)
        add(reinterpret_cast<void*>(at), kind);
}

void pack_range(const void* p, usize bytes) {
    Store& s = store();
    if (!s.table) return;
    {
        SpinGuard g(s.adding);
        if (s.off || s.paused) return;
        if (!s.started) {
            s.started = true;
            measure();
            if (!start()) {
                s.off = true;
                return;
            }
        }
    }
    uptr at = (reinterpret_cast<uptr>(p) + block_size - 1) & ~uptr(block_size - 1), end = reinterpret_cast<uptr>(p) + bytes;
    for (; at + block_size <= end; at += block_size) {
        Chunk* c = find_chunk(at & ~uptr(arena_chunk_size - 1));
        if (!c) continue;
        SpinGuard g(c->lock);
        usize b = (at - c->base) / block_size;
        if (c->live && (c->state[b] == Open || c->state[b] == Watched)) store_block(*c, b);
        count_cuts(*c);
    }
}

void remove_range(const void* p, usize bytes, bool keep) {
    uptr at = reinterpret_cast<uptr>(p), end = (at + bytes) & ~uptr(arena_chunk_size - 1);
    for (at = (at + arena_chunk_size - 1) & ~uptr(arena_chunk_size - 1); at < end; at += arena_chunk_size) {
        remove_chunk(reinterpret_cast<void*>(at), keep);
        if (store().started && store().faults_fd < 0) mprotect(reinterpret_cast<void*>(at), arena_chunk_size, PROT_READ | PROT_WRITE);
    }
}

bool active() { return store().started && !store().off; }

bool reports() {
    static const bool on = std::getenv("FTLC_MEM") != nullptr;
    return on;
}
void report(const char* when) {

    if (!reports()) return;
    main_thread = gettid();
    Store& s = store();
    auto seconds = [](clockid_t c) {
        timespec t{};
        clock_gettime(c, &t);
        return double(t.tv_sec) + double(t.tv_nsec) / 1e9;
    };
    static const double start = seconds(CLOCK_MONOTONIC);
    char text[64] = {};
    long total = 0, resident = 0;
    if (int fd = ::open("/proc/self/statm", O_RDONLY | O_CLOEXEC); fd >= 0) {
        if (pread(fd, text, sizeof text - 1, 0) > 0) std::sscanf(text, "%ld %ld", &total, &resident);
        ::close(fd);
    }
    usize open[kinds] = {}, stored[kinds] = {}, packed[kinds] = {}, known = 0;
    for (usize k = 0, n = s.chunks.load(); k < n; ++k)
        if (const Chunk& c = *s.ring[k]; c.live)
            for (usize b = 0; b < chunk_blocks; ++b)
                if (c.state[b] == Stored) ++stored[usize(c.kind)], packed[usize(c.kind)] += Pool::cells(c.size[b]) * sizeof(Cell);
                else ++open[usize(c.kind)];
    static const char* names[] = {"nodes", "tree", "tokens", "text", "names", "heap", "ir", "body", "body2"};
    for (usize k = 0; k < kinds; ++k) known += (open[k] >> 4) + (s.pools[k].mapped >> 20);
    std::fprintf(stderr, "MEM %-9s %.1f s, %.1f s cpu, %zu restores, %zu cuts; rss %ld MB, other %ld, budget %ld; open/stored/packed/pool/restores:", when, seconds(CLOCK_MONOTONIC) - start, seconds(CLOCK_PROCESS_CPUTIME_ID), usize(s.restores), usize(max<i64>(s.cuts, 0)), resident >> 8, (resident >> 8) - long(known), long(s.budget >> 20));
    for (usize k = 0; k < kinds; ++k)
        if (open[k] || stored[k] || s.restores_of[k])
            std::fprintf(stderr, " %s %zu/%zu/%zu/%zu/%zuk", names[k], open[k] >> 4, stored[k] >> 4, packed[k] >> 20, s.pools[k].mapped >> 20, usize(s.restores_of[k]) / 1000);
    std::fprintf(stderr, "; largest new block %ld MB\n", largest_block.exchange(0) >> 20);
    static const u64 tick0 = ticks();
    static const double time0 = seconds(CLOCK_MONOTONIC);
    const double each = (seconds(CLOCK_MONOTONIC) - time0) / double(max<u64>(ticks() - tick0, 1));
    rusage ru{};
    getrusage(RUSAGE_SELF, &ru);
    std::fprintf(stderr, "COST %-9s main cpu %.1f, system %ld, faults %zu", when, seconds(CLOCK_THREAD_CPUTIME_ID), long(ru.ru_stime.tv_sec), usize(s.faults));
    static const char* what[] = {"wait", "unpack", "write", "open", "read", "pack", "drop", "move", "measure"};
    for (int t = 0; t < 2; ++t) {
        std::fprintf(stderr, t ? "; others" : "; main");
        for (usize k = 0; k < costs; ++k) {
            // The unpacking is inside the opening.
            u64 n = spent[t][k];
            if (k == Opens) n -= min<u64>(n, spent[t][Unpacks] + spent[t][Writes]);
            std::fprintf(stderr, " %s %.1f", what[k], double(n) * each);
        }
    }
    std::fprintf(stderr, "\n");
}
Stats stats() {
    Store& s = store();
    return {u64(s.stored.load()), u64(s.packed.load()), s.restores.load()};
}

}
#else
namespace Ftl::Cold {
void add(void*, Kind) {}
void watch_heap(bool) {}
void end_packing(usize) {}
void prepare() {}
void use(const void*, usize) {}
void remove(void*) {}
void add_range(const void*, usize, Kind) {}
void pack_range(const void*, usize) {}
void trim_heap() {}
void retire_heap() {}
void remove_range(const void*, usize, bool) {}
bool active() { return false; }
bool reports() { return false; }
void report(const char*) {}
Stats stats() { return {}; }
}
#endif
