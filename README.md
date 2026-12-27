# FEX-EMU-ANDROID

Android ARM64 launcher and integration workspace for x86-64 Linux user-space translation.

> Status: bootstrap scaffold. This repository does not yet contain a working FEX/Box64 runtime, a Linux rootfs, or game compatibility guarantees.

## Architecture
- Android app: Java UI and JNI boundary.
- Native layer: C++20 diagnostics, ELF inspection and runtime orchestration interfaces.
- Linux guest: PRoot/rootfs integration is a separate runtime task.
- CPU translation: Box64 and FEX are upstream projects and must be built for the target environment.
- Graphics: Vulkan is queried from Android's system driver. Mali support must be validated on-device; Adreno Turnip drivers are not a Mali solution.

## Build
Open the repository in Android Studio/AndroidIDE with Android SDK, NDK and CMake installed. Build the `:app` module. The current app is a diagnostic scaffold, not an x86-64 emulator.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) and [docs/COMPATIBILITY.md](docs/COMPATIBILITY.md).
