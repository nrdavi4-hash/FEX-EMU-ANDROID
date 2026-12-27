# FEXCore Android bridge — integration status

## What this change does

- Adds an Android native probe for `libFEXCore.so` using `dlopen`/ `dlsym`.
- Checks the exported public factory symbol `FEXCore::Context::Context::CreateNewContext`.
- Exposes the result in the native diagnostics screen.
- Links Android's dynamic-loader library (`libdl`) in the app's CMake target.

## What it does not do

This is an ABI/loading bridge, **not yet the FEXCore engine integration**. The APK does not currently package `libFEXCore.so`, so the expected diagnostic is that the library is unavailable. No FEX context is created and no guest instruction is executed by FEXCore.

The pinned upstream FEX revision is `7a1cbc1257ac92980b51d440840c9d8eaf8575c3`. Its FEXCore CMake target is built from the FEXCore subtree, but it depends on upstream targets including `fmt::fmt`, `xxHash::xxhash`, `FEXHeaderUtils`, `CodeEmitter`, `cephes_128bit`, and `unordered_dense::unordered_dense`, plus generated IR/config headers. The full FEX frontend CMake project rejects Android as a supported OS; therefore the frontend cannot simply be added to the Android app with `add_subdirectory(native/third_party/FEX)`.

## Next required engineering work

1. Build the pinned FEXCore subtree for Android arm64-v8a with a dedicated CMake superbuild that supplies all required dependencies and generated headers without building the Linux frontend.
2. Package the resulting `libFEXCore.so` under `app/src/main/jniLibs/arm64-v8a/` (or an equivalent Gradle external-native artifact).
3. Replace this probe with a real FEXCore context owner, including host-feature detection, guest memory mapping, signal/fault integration, syscall callbacks, thread lifecycle, and teardown.
4. Route only validated plain ELF x86-64 test programs through that context before attempting any Orbis-specific workload.

## Compatibility warning

FEXCore is a user-mode x86/x86-64 translation library, not a PS4 emulator. It does not implement SELF decryption, PKG/PFS installation, Orbis syscalls/HLE, PS4 GPU command processing, or AMD GCN shader translation. A successful Android APK build only validates compilation; it does not prove PS4 game compatibility.
