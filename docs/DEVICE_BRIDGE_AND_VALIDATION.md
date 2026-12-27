# Device bridge and validation status

**Status: integration scaffolding committed; no phone-side execution result is claimed.**

## ARM64 build

The workflow `.github/workflows/bachata-arm64-runtime.yml` attempts to build the pinned Bachata ARM64 shadPS4 core and its managed Debian/glibc runtime in Debian Trixie on a GitHub-hosted x86-64 runner.

This is a cross-compiled **Linux AArch64/glibc runtime**, not an Android NDK shared library and not an APK. It is intentionally built off-device because the upstream runtime builder expects an AMD64 Debian host with synchronized AMD64/ARM64 multiarch packages. A normal Termux ARM64 shell does not meet that builder contract.

Expected artifact paths:
- `android/BachataS4/app/src/main/assets/runtime/runtime.zip`
- `android/BachataS4/app/src/main/assets/runtime/manifest.json`
- `runtime/build/shadps4-arm64-stage/bin/shadps4-arm64`
- FEXCore smoke and guest-harness probes.

A workflow file being committed is not evidence that the build passed. Check the GitHub Actions run and its artifact before calling the runtime compiled.

## Termux bridge

The Android app now contains a permission-gated, read-only Termux diagnostics action:
- Java bridge: `app/src/main/java/com/davi/fexemu/TermuxBridge.java`
- UI entry: `Conectar ao Termux / Diagnóstico`
- Manifest permission: `com.termux.permission.RUN_COMMAND`

It sends a fixed diagnostics command only; it does not install packages, run arbitrary game paths, build the emulator, or start a PS4 title.

Termux requires the user to install/open Termux, enable `allow-external-apps=true` in `~/.termux/termux.properties`, and explicitly grant the app's `RUN_COMMAND` permission in Android settings. This permission is security-sensitive because it allows an external app to run commands in the Termux environment. Do not grant it to APKs you do not trust.

Official instructions: https://github.com/termux/termux-app/wiki/RUN_COMMAND-Intent

## Mali Vulkan diagnostics

`native/graphics/VulkanRenderer.cpp` now reports:
- Vulkan physical-device name, vendor/device IDs, API and driver version;
- Mali candidate identification (device name / ARM vendor ID);
- graphics and compute queue availability;
- device-local heap size;
- swapchain, timeline semaphore, descriptor indexing and dynamic-rendering extension availability.

This is a capability inventory only. It does not create an Android presentation surface, test present support, connect the Vortek transport, translate PS4 GCN shaders, or render a PS4 frame. The A17's Mali-G57 result must be collected from the actual phone.

## Remaining integration blockers

1. Run and inspect the ARM64 runtime workflow; fix its first real build failure if any.
2. Add an Android runtime installer for the generated runtime ZIP with manifest/hash verification and safe extraction.
3. Port the Bachata Android host pieces required by the runtime (runtime service, X server, Vortek server/client handshake, lifecycle, input and output surface) rather than launching a glibc ELF directly from the Bionic app process.
4. Create a Vulkan Android surface and verify queue presentation on the Galaxy A17 Mali-G57.
5. Connect the game-launch UI only after the runtime service returns a real Running event and a presented-frame event.
6. Test a legally owned, supported, unprotected homebrew/test title and preserve logs/screenshot as evidence.

## Current truthful status

- ARM64 source fork pinned: yes.
- Reproducible build workflow added: yes; result pending.
- Android Termux diagnostics bridge: implemented in source; APK build and on-device permission test pending.
- Mali Vulkan capability reporting: implemented in source; NDK build and phone output pending.
- Runtime installer / Vortek bridge / Android surface presentation: not implemented in this app.
- PS4 game launch and frame presentation on SM-A175F: not tested and not claimed.
