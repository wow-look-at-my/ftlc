// Unreal on Linux compiles only as clang: claim the clang version Epic ships.
#pragma once

#define __clang__ 1
#define __clang_major__ 20
#define __clang_minor__ 1
#define __clang_patchlevel__ 8
#define __clang_version__ "20.1.8 (ftlc)"

// Only selects which `#pragma clang diagnostic` to emit; ftlc ignores those.
#define __has_warning(x) 0

// Epic's sysroot has a C library whose SIGSTKSZ is a constant.
#ifdef __aarch64__
#define SIGSTKSZ 16384
#else
#define SIGSTKSZ 8192
#endif
