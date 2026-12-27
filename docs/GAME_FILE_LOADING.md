# Game file library and loading status

## Implemented in the Android app

- Dark native Android library screen.
- Android Storage Access Framework picker for user-selected files.
- Read-only identification by filename extension: `.pkg` and `boot.bin`.
- Display name and file size.
- Explicit status text so file selection is not confused with game execution.

## Not implemented

This screen does not install, decrypt, unpack, patch, boot, or execute a PlayStation game.

### PKG

A PKG is a package/container format. Supporting it requires a correct package parser and installer workflow, content metadata handling, and the corresponding console operating-system services. Selecting a PKG is not equivalent to launching a game.

### boot.bin

The name `boot.bin` is not enough to identify a universal PS4 boot image format. Before implementing a loader, the project must define the exact source, platform, binary format, expected header, architecture, and entry-point contract. This app deliberately does not execute arbitrary binary data.

### PS4 execution requirements

A real PS4-compatible runtime needs, at minimum, an Orbis ELF loader, kernel and system-library HLE, memory and thread primitives, filesystem and app services, CPU translation, GPU command/shader translation to the Android Vulkan driver, audio/input services, and device validation. Box64 and Wine do not provide those PS4 components.

## Next engineering milestones

1. Specify and test a read-only PKG metadata parser against legally obtained test packages.
2. Define precisely what `boot.bin` means for this project and document its binary format.
3. Design a separate Orbis runtime interface; keep it disabled until a real implementation exists.
4. Add a test suite for malformed, truncated, oversized, and unsupported files.
5. Only enable a Play action after a compatible runtime is integrated and tested.

No game compatibility is claimed by this UI.
