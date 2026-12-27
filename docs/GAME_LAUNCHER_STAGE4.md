# Game Launcher / Orbis Runtime — Stage 4 foundation

## Connected path

- Android library card **Jogar** calls `MainActivity.nativeLaunchGameFd`.
- JNI forwards the selected file descriptor to `GameLauncher::prepareFileDescriptor`.
- GameLauncher identifies PS4 PKG, SELF, or a plain ELF candidate.
- Plain ELF64 x86-64 ET_EXEC/ET_DYN files are passed to the bounded `OrbisElfLoader` (128 MiB cap).
- The launcher reports host CPU ABI, Box64/FEX configuration status, and Vulkan device diagnostics.

## Limits — this is not a working PS4 emulator

- PKG parsing currently reads metadata and selected safe unencrypted metadata; it does not stage or mount game PFS.
- SELF containers are detected but not decrypted, unwrapped, or executed.
- ELF preparation allocates a temporary guest image. It does not execute the entry point; the image is released after the report is returned.
- Box64 and FEX are reported as optional Linux x86-64 runtime components. Neither implements the PS4 Orbis ABI.
- Vulkan diagnostics report host GPU/device capability only. They do not translate PS4 GPU commands to Mali.
- No PS4 x86-64 interpreter/JIT, process/thread scheduler, Orbis syscall/HLE implementation, PS4 module loader, GCN command processor, or shader translation backend is supplied by this change.

## Test expectations

1. Import a PKG and press **Jogar**: the launcher should recognize PKG and explain that PFS staging and Orbis execution are not implemented.
2. A plain ELF64 x86-64 ET_EXEC/ET_DYN can be prepared within the configured memory bound, if supplied through a seekable regular file descriptor.
3. Do not interpret “PREPARAÇÃO ELF CONCLUÍDA” as “game started”.

References:
- OpenOrbis PS4 ELF specification: https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/wiki/PS4-ELF-Specification
- OpenOrbis toolchain: https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain
- Box64: https://github.com/ptitSeb/box64
- FEX: https://github.com/FEX-Emu/FEX
