# Android PS4 port: verified blockers and implementation plan

**Status: research/porting plan only. No PS4 game execution is implemented by this document.**

## Verified upstream constraints

- Upstream shadPS4 currently identifies Windows, Linux and macOS as supported desktop platforms. Android is not listed as a supported platform.
- Its published quick-start requirements specify an x86-64-v3 CPU, Vulkan 1.3 with required extensions, and a desktop operating-system environment. An ARM64 Android phone does not satisfy the stated CPU/OS target.
- FEX is an x86/x86-64-to-ARM64 translator for Linux environments. The FEX FAQ explicitly says the complete FEX Linux emulation environment is not supported on Android because Android's syscall, filesystem and GPU-device environment differs. FEXCore can be compiled as a library for Android, but that alone does not provide a usable PS4 emulator.
- Therefore, adding the shadPS4 submodule to this Android APK or calling FEX from the Play button cannot make a PS4 PKG boot.

References:
- https://github.com/shadps4-emu/shadPS4
- https://github.com/shadps4-emu/shadPS4/wiki/I.-Quick-start-%5BUsers%5D
- https://wiki.fex-emu.com/index.php/FAQ
- https://github.com/FEX-Emu/FEX

## Existing repository state inspected

- `native/launcher/GameLauncher.cpp` recognizes the PS4 PKG magic and correctly reports that it cannot execute the package.
- `native/orbis/OrbisRuntime.cpp` performs limited plain ELF64 x86-64 pre-validation; it is not a SELF loader.
- `native/orbis/OrbisProcessManager.cpp` uses an experimental instruction interpreter fallback. The FEX thread bridge remains disconnected.
- `native/fex/FexManager.cpp` intentionally returns false from `isApiAvailable()`; this prevents a context-only FEX wrapper from being mistaken for working guest execution.
- `native/graphics/VulkanRenderer.cpp` provides Android Vulkan host diagnostics/infrastructure, not a PS4 GCN command processor or shader translator.
- `.gitmodules` already references upstream shadPS4, but a Git submodule reference does not port its source or make its desktop dependencies Android-compatible.

## Required work, in dependency order

1. **Platform feasibility prototype:** build a minimal ARM64 Android-native executable using only the Android NDK and Vulkan. Record ABI, Vulkan API version, required extensions, memory limits and device-driver behavior on the target phone.
2. **Choose a CPU architecture:** do not treat FEX as a complete PS4 solution. Evaluate a native ARM64 implementation/port of the guest x86-64 execution layer, with tests for CPU state, exceptions, memory mapping and thread lifecycle.
3. **Port the PS4 loader/runtime:** implement legal, unprotected test ELF loading, dynamic linking, TLS, module loading, process/thread lifecycle, and incrementally tested Orbis HLE services. Protected SELF content must not be treated as plain ELF.
4. **Port graphics:** implement PS4 GPU command processing and shader translation to Android Vulkan. Host Vulkan enumeration alone is insufficient.
5. **Add system services:** audio, input, filesystem, save data, timing, synchronization and app lifecycle.
6. **End-to-end validation:** use legally obtained, unprotected homebrew/test binaries first. Record each stage and the first failing operation. Only report a game as booted after guest code executes and renders a frame.

## Acceptance criteria

A PS4 Android milestone is not complete until all of the following are demonstrated on an actual ARM64 Android device:
- APK builds for the intended Android ABI.
- A documented test executable is loaded by the PS4 core, not by a generic ELF demo path.
- CPU execution, memory, loader, Orbis HLE and thread tests pass.
- A guest graphics test is translated and rendered through Android Vulkan.
- Logs identify the tested device, ABI, input format, completed stages and first failure.
- No UI or diagnostic message claims a PKG is playable merely because its magic/header was recognized.

## Current conclusion

The present Galaxy A17 4G / Mali-G57 Android target is not a supported upstream shadPS4 platform. A real port is a substantial independent engineering project; there is no honest two-file patch that can make arbitrary PS4 PKGs execute. This repository should keep reporting PS4 execution as **not implemented** until the acceptance criteria above pass.
