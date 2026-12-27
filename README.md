# FEX-EMU-ANDROID

Android ARM64 launcher and integration workspace for x86-64 Linux user-space translation.

> **Status: experimental integration scaffolding.** The repository contains scripts to prepare an ARM64 Debian rootfs and launch Box64 through PRoot, but no on-device execution has been validated yet. It is not a ready-to-play PC emulator.

## Components
- Android Java/JNI diagnostics.
- Box64 and FEX pinned as submodules.
- ARM64 Box64 build helper.
- ARM64 Debian rootfs preparation script.
- PRoot launch scripts for Linux x86-64 and optional Wine x86-64 WOW64.
- Vulkan host diagnostics; no guest graphics bridge yet.

## Build
- Android APK: see `.github/workflows/android-build.yml`.
- Box64: `bash scripts/init-submodules.sh`, then use an ARM64 Linux environment and `bash scripts/build-box64.sh`.
- Rootfs: on an ARM64 Linux host, install debootstrap and run `bash scripts/prepare-rootfs.sh`.

## Run
Install PRoot in Termux, place the extracted rootfs at `$HOME/fexemu/rootfs-arm64`, and install Box64 into that rootfs. Then use `scripts/run-linux-x64.sh` with a Linux x86-64 ELF path inside the rootfs.

For Wine, read [docs/WINE_WOW64.md](docs/WINE_WOW64.md). For Mali graphics limitations, read [docs/GRAPHICS_MALI.md](docs/GRAPHICS_MALI.md). For PS4 emulation feasibility and the separate porting milestones, read [docs/PS4_PORTING_STATUS.md](docs/PS4_PORTING_STATUS.md).

## Important
The Android app cannot simply load a glibc Linux Box64 executable as a JNI library. Process isolation, Android sandbox restrictions, rootfs permissions and graphics ABI bridging still need device-level engineering and tests.
