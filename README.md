# FEX-EMU-ANDROID

Android ARM64 launcher and integration workspace for x86-64 Linux user-space translation.

> **Status: bootstrap / early integration.** This repository is not yet a working PC-game emulator. It does not currently launch x86-64 processes, include a configured Linux rootfs, integrate FEXCore, or provide Windows/Wine game support.

## Current structure
- Android Java app and JNI diagnostics.
- C++20 native layer.
- Box64 and FEX pinned as Git submodules.
- Basic ELF architecture inspection.
- Initial Vulkan loader diagnostics.
- Box64 Linux ARM64 build helper and runtime integration notes.

## Build the Android diagnostic APK
Use Android SDK, NDK and CMake 3.22.1, then build the `:app` module in Android Studio/AndroidIDE. This builds the diagnostic shell only.

## Build Box64
Run `bash scripts/init-submodules.sh`, then run `bash scripts/build-box64.sh` from an ARM64 Linux distribution with glibc (such as an ARM64 PRoot distro). The script is not intended for native Termux.

Read [docs/BOX64_RUNTIME.md](docs/BOX64_RUNTIME.md) before attempting runtime setup.

## Mali GPU
The Android device's vendor Vulkan driver is the starting point for Mali. Adreno Turnip drivers are not a Mali driver. Linux guest graphics still needs a separate, tested graphics bridge.

## Honest compatibility status
No game compatibility is claimed until a real x86-64 Linux test binary is launched successfully, followed by documented tests for each game and graphics path.
