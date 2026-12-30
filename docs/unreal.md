# Build Unreal Engine with FTLC

`unreal/` presents FTLC to UnrealBuildTool as the clang toolchain of a Linux build. The engine's sources stay unmodified.

```bash
cd UnrealEngine
export LINUX_MULTIARCH_ROOT=/path/to/ftlc/unreal
export FTLC=/path/to/ftlc/build/stage2
Engine/Build/BatchFiles/RunUBT.sh UnrealGame Linux Development -NoPCH -NoSharedPCH -NoUBA -NoDebugInfo -NoDumpSyms
```

The shim needs Node.

## How it works

- A compile checks one file. The link compiles the whole program in one process.
- FTLC links no prebuilt library. The shim builds each third-party library from the source in the engine tree, with the recipe in `unreal/libs.json`, and keeps the objects in `build/unreal-libs`.
- A library without a recipe is not linked. The shim prints its name.
- ISPC objects are dropped. The engine uses its C++ versions.

## Memory

The link compresses the data it does not use at the moment. The limit is a share of the machine's memory. Set `FTLC_COLD_MB` when a container has less than the machine reports.

```bash
export FTLC_COLD_MB=11000
```

`FTLC_SYMS=1` adds a symbol table to the program.

## Limits

- The program is headless. SDL has only its dummy and offscreen drivers, and there is no Vulkan and no `dlopen`.
- A game needs cooked content. Without it, the engine stops at the default material.
