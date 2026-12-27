# FEXCore runtime wrapper

`native/fex/Fex.h` and `native/fex/Fex.cpp` wrap the public FEXCore API from the pinned upstream revision.

The wrapper calls `CreateNewContext`, registers the signal/syscall/thunk services, calls `InitCore`, and exposes `CreateThread`, `ExecuteThread`, and `DestroyThread`.

It deliberately requires concrete host implementations of the signal, syscall, and thunk interfaces. It does not invent those services.

## What is still required

- ARM64 host-feature discovery and a valid `HostFeatures` object.
- A guest address-space layout compatible with FEXCore JIT and executable-memory requirements.
- ELF loading, relocations, stack, TLS, x86-64 register and segment initialization.
- Linux syscall, signal/fault, memory mapping/protection and thread implementations.
- An Android-compatible runtime environment.

The wrapper is not added to the APK target until FEXCore and its generated headers are built together. The current app does not yet provide the required services.

**This does not execute PS4 games.** PS4 binaries additionally require SELF/ELF handling, Orbis HLE/syscalls, and PS4 GPU command/shader translation.
