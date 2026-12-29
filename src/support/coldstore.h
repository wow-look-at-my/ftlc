
#pragma once
#include "support/containers.h"

// The cold store bounds the memory of a very large link. It compresses the blocks of an arena chunk that no code used
// lately, and it gives their pages back to the system. An access to such a block faults, and the fault handler restores
// the block at the same address. So the store changes no pointer and no result.
//
// A process below its memory limit starts it only for pack_range. The limit is 11/16 of the memory of the machine;
// FTLC_COLD_MB sets it. FTLC_COLD_AREAS sets the number of memory areas that the process can have.
namespace Ftl::Cold {

// Memory of one kind goes away as a whole, and then its packed form does too.
enum class Kind : u8 { Nodes, Tree, Tokens, Text, Names, Heap, Ir, Bodies, Bodies2 };
constexpr usize kinds = 9;
// Registers a chunk of arena_chunk_size bytes, aligned to its size. No system call and no lock can use the memory.
void add(void* chunk, Kind kind);
// Ends the registration. The caller then unmaps the chunk.
void remove(void* chunk);
// The same for the whole chunks inside a buffer that stays where it is. A second call adds what the buffer grew by. An
// owner that keeps the contents asks for them back.
void add_range(const void* p, usize bytes, Kind kind);
void remove_range(const void* p, usize bytes, bool keep);

// Compresses the blocks of a registered buffer now, whatever the memory limit is.
void pack_range(const void* p, usize bytes);

// Clears the free blocks of this thread, and the heap does not use them again. A cleared block packs to nothing.
void retire_heap();
// The same, and it gives the free pages inside the heap back.
void trim_heap();

// While this is on, the store also takes the heap of FTLC's own allocator: strings, vectors, tables. A system
// call then cannot use such a block, because the kernel does not wait for the fault handler. The end of it also ends
// the packing. use() makes a buffer safe for a system call after that.
void watch_heap(bool on);
// The same, but first it makes room for the buffers that go to the system call.
void end_packing(usize bytes);
// A large link gives much memory back in parts. A huge page keeps its memory while any part of it is open.
// The allocator lists its large blocks from here on, so that the store finds them.
void prepare();
void use(const void* p, usize bytes);

// True after the packing started. Work in address order then restores each block once, not once per item.
bool active();
template <class At>
Vec<u32> address_order(usize n, At&& at) {
    Vec<Pair<const void*, u32>> by(n);
    for (usize k = 0; k < n; ++k) by[k] = {at(k), u32(k)};
    std::sort(by.begin(), by.end());
    Vec<u32> order(n);
    for (usize k = 0; k < n; ++k) order[k] = by[k].second;
    return order;
}

struct Stats {
    u64 stored = 0;
    u64 packed = 0;
    u64 restores = 0;
};
Stats stats();
// With FTLC_MEM set, prints the memory of each kind.
bool reports();
void report(const char* when);

// One block of 64-bit words <-> its packed form. 'at' is the block's address: words can point near themselves.
constexpr usize block_size = usize{64} << 10, block_words = block_size / 8;
// The room that pack needs. The form is at its start and the rest is scratch: the fault handler has a small stack.
constexpr usize group_words = 32, groups = block_words / group_words;
constexpr usize form_max = 8 + groups / 8 + block_words / 2 + block_words * 8, packed_max = form_max + block_size + 4096 * sizeof(u16);
usize pack(const u64* words, uptr at, u8* out);
void unpack(const u8* in, uptr at, u64* words);

}
