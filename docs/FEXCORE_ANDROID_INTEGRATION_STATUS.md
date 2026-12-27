# FEXCore Android integration status

## Changes made

- The Android CMake project now discovers the pinned FEXCore source tree.
- When both `libFEXCore.so` for the active Android ABI and the generated headers from the same FEXCore build are present, CMake creates `fexcore_runtime` from `native/fex/Fex.cpp` and links it into `libfexemu.so`.
- JNI diagnostics now distinguish a linked wrapper from a missing library/header package.
- The wrapper's public calls were checked against the repository's pinned FEXCore revision: `CreateNewContext`, `SetSignalDelegator`, `SetSyscallHandler`, `SetThunkHandler`, `InitCore`, `CreateThread`, `ExecuteThread`, and `DestroyThread`.

## Required build inputs

Place the matching Android ARM64 library at:

```
app/src/main/jniLibs/arm64-v8a/libFEXCore.so
```

Pass the generated include directory from that exact FEXCore build to CMake:

```
-DFEXCORE_GENERATED_INCLUDE=<fexcore-build>/include
```

The generated directory must contain `FEXCore/IR/IRDefines.inc`. The upstream FEXCore build also generates configuration headers; do not combine headers generated from a different revision with the shared library.

The pinned FEXCore source is a library subproject, not a self-contained Android build recipe. Its source target depends on upstream targets including `fmt::fmt`, `xxHash::xxhash`, `FEXHeaderUtils`, `CodeEmitter`, and `cephes_128bit`, plus generated IR/configuration headers. The APK CMake file does not fabricate these targets or claim that the library has been built. A dedicated Android ARM64 superbuild still needs to configure the upstream dependency graph correctly.

## Runtime blockers (not hidden by the wrapper)

1. **Syscalls:** FEXCore requires a concrete `FEXCore::HLE::SyscallHandler`. Its required callbacks include syscall dispatch, executable-range queries, and executable-file-section lookup. The current `LinuxSyscalls.cpp` is only a status stub. The existing Orbis HLE registry dispatches registered NIDs; it is not a PS4 kernel syscall implementation.
2. **Signals:** FEXCore's `SignalDelegator` base class is an interface/configuration holder, not an Android POSIX signal router. A real Android signal/fault implementation must preserve and restore host signal state and route guest faults safely. A no-op delegator must not be treated as executable support.
3. **Memory:** `FexGuestMemory::Adapter` currently reads/writes the emulator's vector-backed address space. That is not a FEX JIT guest mapping: FEX needs host-addressable mappings, executable permissions, fault handling, and cache coherency. The adapter is not yet connected to FEXCore.
4. **Loader/process:** The existing loader accepts a restricted plain ELF64 subset and the process manager still invokes the limited interpreter. SELF decryption, PKG/PFS mounting, full PT_LOAD permission mapping, TLS, x86-64 initial CPU state, dynamic imports, and process/thread lifecycle remain incomplete.
5. **Orbis:** The HLE registry is only a registration mechanism. PS4 syscall semantics, module exports/imports, libc/kernel services, synchronization, audio/video/input, and the PS4 GPU command processor/shader translation are not implemented.

## Current execution status

- If the matching prebuilt library and generated headers are absent, the APK builds without compiling the FEX wrapper and continues to use the existing experimental interpreter path.
- If they are supplied, the wrapper is compiled and linked, but it still has no concrete runtime service provider and is not called by the game-launch path.
- Therefore, this change **does not make x86-64 programs or PS4 games executable yet**. A green APK build only proves compilation of the configured targets; it does not prove FEX runtime correctness or game compatibility.

## Upstream references

- [Pinned FEXCore Context API](https://github.com/FEX-Emu/FEX/blob/7a1cbc1257ac92980b51d440840c9d8eaf8575c3/FEXCore/include/FEXCore/Core/Context.h)
- [Pinned FEXCore syscall interface](https://github.com/FEX-Emu/FEX/blob/7a1cbc1257ac92980b51d440840c9d8eaf8575c3/FEXCore/include/FEXCore/HLE/SyscallHandler.h)
- [Pinned FEXCore build target and dependencies](https://github.com/FEX-Emu/FEX/blob/7a1cbc1257ac92980b51d440840c9d8eaf8575c3/FEXCore/Source/CMakeLists.txt)
- [FEXCore README](https://github.com/FEX-Emu/FEX/blob/main/FEXCore/Readme.md)
- [FEX FAQ: Android vs FEXCore](https://wiki.fex-emu.com/index.php/FAQ)
