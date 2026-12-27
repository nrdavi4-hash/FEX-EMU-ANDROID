# FEXCore runtime wrapper

`native/fex/Fex.h` and `native/fex/Fex.cpp` wrap the public FEXCore API from the pinned upstream revision.

The Android CMake project now conditionally compiles this wrapper as `fexcore_runtime` and links it into `libfexemu.so` **only when** both of these inputs are present:

- `app/src/main/jniLibs/<ABI>/libFEXCore.so`
- the generated include directory from the exact same FEXCore build, passed as `FEXCORE_GENERATED_INCLUDE`

The wrapper calls `CreateNewContext`, registers externally-owned signal/syscall/thunk services, calls `InitCore`, and exposes `CreateThread`, `ExecuteThread`, and `DestroyThread`. These signatures were checked against the pinned upstream `Context.h`.

## What the current APK does

The repository does not yet contain an Android ARM64 `libFEXCore.so` or its matching generated headers. Therefore the ordinary APK build deliberately skips compiling the wrapper and continues to use the experimental interpreter path. JNI diagnostics report whether the wrapper was actually linked.

## What is still required before FEX can execute a test ELF

- A dedicated Android ARM64 superbuild for the pinned FEXCore revision and its dependencies.
- ARM64 host-feature discovery and allocator/configuration initialization.
- A real Android signal/fault delegator.
- A concrete syscall handler and executable-range/file-section callbacks.
- Host-addressable guest mappings with correct page permissions, faults, and code-cache coherency. The existing vector-backed `FexGuestMemory::Adapter` is not a FEX JIT memory implementation.
- ELF segment mapping, relocations, stack, TLS, initial x86-64 CPU state, and thread lifecycle.
- An integration test that runs a tiny known Linux x86-64 ELF and checks its exit status.

## Orbis / PS4 is a separate layer

FEXCore translates x86-64 user-mode instructions to AArch64. It does not implement PS4 SELF/PKG/PFS, Orbis kernel syscalls, PS4 system libraries, or the PS4 GPU command processor/shader pipeline. The current Orbis HLE registry only provides a place to register NID handlers; it is not a complete Orbis runtime.

**No PS4 game is executable from this change.** A successful Android APK build only verifies the targets that were actually enabled. See [FEXCORE_ANDROID_INTEGRATION_STATUS.md](FEXCORE_ANDROID_INTEGRATION_STATUS.md) for the detailed boundary and build inputs.
