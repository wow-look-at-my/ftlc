
#pragma once
#include "support/containers.h"

// The cold store bounds the memory of a very large link. It compresses the blocks of an arena chunk that no code used
// lately, and it gives their pages back to the system. An access to such a block faults, and the fault handler restores
// the block at the same address. So the store changes no pointer and no result.
//
// A program below the budget never starts it. The budget is an eighth of the machine's memory; FTLC_COLD_MB sets it.
// Restored blocks raise it, up to twice that.
namespace Ftl::Cold {

// Memory of one phase goes away at the end of the phase, and then its packed form does too.
enum class Phase : u8 { Front, Back };
// Registers a chunk of arena_chunk_size bytes, aligned to its size. No system call and no futex can use the memory.
void add(void* chunk, Phase phase);
// Ends the registration. The caller then unmaps the chunk.
void remove(void* chunk);
// The same for the whole chunks inside a buffer. An owner that keeps the contents asks for them back.
void add_range(const void* p, usize bytes, Phase phase);
void remove_range(const void* p, usize bytes, bool keep);

struct Stats {
    u64 stored = 0;
    u64 packed = 0;
    u64 restores = 0;
};
Stats stats();

// One block of 64-bit words <-> its packed form. 'at' is the block's address: words can point near themselves.
constexpr usize block_size = usize{64} << 10, block_words = block_size / 8;
constexpr usize packed_max = block_words / 2 + block_words * 8;
usize pack(const u64* words, uptr at, u8* out);
void unpack(const u8* in, uptr at, u64* words);

}
