# shadPS4 upstream reference

This repository tracks the upstream shadPS4 source as a Git submodule at
`native/third_party/shadPS4-reference`, pinned to:

- Repository: https://github.com/shadps4-emu/shadPS4
- Commit: `cc8e0583ecf37cfe1f6c48934e055ba8bda1196c`
- License: GPL-2.0

## Initialize the reference checkout

Run from the repository root:

```bash
bash scripts/init-shadps4-reference.sh
```

The script uses a shallow submodule checkout and verifies the pinned revision.
The normal Android build does not initialize or compile this submodule.

## What we can study and port

Upstream source areas worth auditing for selective, isolated ports:

- `src/core/file_format` and `src/core/loader`: PS4 file-format and executable-loader behavior.
- `src/core/kernel`: Orbis kernel/HLE design and syscall-facing abstractions.
- `src/core/libraries` and `src/core/aerolib`: user-mode system-library and NID handling.
- `src/core/thread.cpp`, `src/core/tls.*`, and signal handling: thread/TLS/process behavior.
- `src/shader_recompiler` and `src/video_core`: GCN shader translation and GPU command processing.
- `src/input` and common utilities: input and platform-independent helpers.

## Porting boundary

shadPS4 is a desktop emulator, not an Android ARM64 drop-in library. Its native x86-64 execution assumptions, desktop platform layer, build dependencies, and Vulkan/GCN renderer need substantial adaptation for Android ARM64 and Mali-G57. FEXCore provides user-mode x86-64-to-AArch64 translation; it does not replace Orbis kernel HLE, PS4 file loading, or GPU translation.

Do not copy source files into this project without preserving GPL-2.0 notices and checking dependency/license compatibility. Keep the upstream submodule as a separately tracked reference until each port has a defined API boundary, Android build target, and test.

## Current status

This submodule is source research only. It does not make PKG/SELF decryption, PFS mounting, Orbis syscalls, game execution, or PS4 graphics available in this Android app.
