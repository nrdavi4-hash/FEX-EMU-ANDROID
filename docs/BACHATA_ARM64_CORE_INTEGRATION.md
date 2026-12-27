# Bachata S4 / shadPS4 ARM64 core integration

**Current milestone: source dependency pinned. The Android APK does not yet launch this core.**

## What changed

The `shadPS4` submodule now points to the ARM64-focused shadPS4 fork linked by the Bachata S4 project:

- Repository: https://github.com/zenithblue-oss/shadps4-arm64
- Pinned commit: `be6bc2e9c60799e071dd2fafa6216e8d80ec619c`
- Upstream Android project/reference: https://github.com/JICA98/Bachata-S4
- Latest release inspected: https://github.com/JICA98/Bachata-S4/releases/tag/v0.2.8

The core fork's CMake exposes `ENABLE_BACHATA_RUNTIME` and `ENABLE_FEX_GUEST_CPU`. Its `runtime/scripts/build-shadps4-arm64.sh` cross-compiles a Linux AArch64 `shadps4` executable and enables the FEX guest CPU backend. `runtime/scripts/build-runtime-debian.sh` then builds/packages a managed Debian/glibc runtime.

## What this does NOT do yet

- It does not compile the core as an Android NDK shared library.
- It does not add the managed runtime to this project's APK.
- It does not connect this project's Play button to the Bachata runtime service.
- It does not prove Vulkan presentation works on the Galaxy A17 Mali-G57.
- It does not prove that any PKG boots on this phone.

The current `app/src/main/cpp/CMakeLists.txt` builds this project's existing native sources and does not add the `shadPS4` CMake project. The submodule pin is a source acquisition step, not a completed runtime integration.

## Device compatibility

Bachata S4 is experimental and documents recent high-end Snapdragon/Adreno devices as the most practical target. Its release notes also describe PanVK support for a limited set of Mali devices. The public compatibility searches performed for this integration did not find a report for Samsung `SM-A175F` / Galaxy A17 / Mali-G57 MC2.

Therefore, Mali-G57 support on this exact phone remains **unverified**. A PanVK build existing does not establish compatibility with every Mali generation or Android driver.

## Next engineering stages

1. Build the pinned core and managed Debian runtime in a reproducible Linux ARM64 cross-build environment.
2. Verify the resulting ELF architecture, dynamic dependencies, FEX guest backend and runtime manifest.
3. Port the Bachata Android host/runtime bridge into this app, preserving process lifecycle, display, audio, controller and log transport.
4. Integrate the Vulkan transport and test the actual Mali-G57 system driver path; do not assume Adreno Turnip works on Mali.
5. Connect the Play button only after the runtime service reports a successful launch.
6. Test a legally owned, supported, unprotected homebrew/test title first; then record game-specific results. Do not claim general PKG support based only on package recognition.

## License and provenance

The referenced core uses GPL-2.0-or-later SPDX notices in its source. Preserve its license notices and review all submodule/component licenses before redistributing a combined APK. The pinned upstream commit is unsigned; verify source provenance and release checksums before using prebuilt binaries.

## References

- https://github.com/JICA98/Bachata-S4
- https://github.com/zenithblue-oss/shadps4-arm64
- https://github.com/JICA98/Bachata-S4/releases/tag/v0.2.8
- https://github.com/shadps4-emu/shadPS4
- https://github.com/FEX-Emu/FEX
