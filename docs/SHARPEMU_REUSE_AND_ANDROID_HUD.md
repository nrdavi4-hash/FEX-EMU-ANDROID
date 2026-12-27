# SharpEmu reuse audit and Android performance HUD

SPDX-License-Identifier: GPL-2.0-or-later

## Adapted into this Android/C++ project

- The native guest address-space abstraction and bounds/permission checks in `native/memory/GuestMemory.*` follow the architectural shape of SharpEmu's `IVirtualMemory`, `VirtualMemory`, and `VirtualMemoryRegion`.
- `native/cpu/X64Flags.*` ports a small, explicit subset of x86-64 arithmetic/logic flag behavior.
- `native/cpu/X64Interpreter.*` is a deliberately small interpreter, not a port of SharpEmu's complete `X64InterpreterBackend.cs`.
- `native/orbis/OrbisProcessManager.cpp` maps one plain ELF image and one stack, then calls the experimental interpreter.
- `PerformanceHud.java` adapts the idea of SharpEmu's `PerfOverlay.cs` to Android's `Choreographer`, `Debug.MemoryInfo`, and process CPU-time APIs.

## HUD metric semantics

- **FPS UI / Frame time UI**: Android dashboard frame cadence measured by Choreographer. It is not guest-game FPS.
- **CPU do processo**: app process CPU time divided by wall time and normalized by logical processor count.
- **RAM PSS**: Android process proportional set size.
- **Heap Java**: current Java heap allocation.
- **GPU utilization**: N/D. Android's public app APIs do not expose a portable per-process GPU utilization counter for this target.
- **FPS do jogo**: N/D until the guest VideoOut flip/present path is connected to a real renderer.

## Not copied wholesale

The following SharpEmu components are not drop-in Android modules:

- `X64InterpreterBackend.cs`: depends on the C# runtime, Iced decoder, CPU context, dispatcher, HLE imports, memory interfaces, and guest-thread scheduler. A partial port would silently omit required CPU semantics.
- `X64InterpreterGuestThreadScheduler.cs`: depends on SharpEmu's guest-thread execution context, TLS mapping, dispatcher, import stubs, and HLE blocking/wakeup contracts. The current native process manager is single-threaded and does not pretend to implement those contracts.
- `SelfLoader.cs`: depends on package/SELF metadata, segment mapping, relocations, module registration, and key/crypto handling. The current ELF loader accepts only plain ELF64 x86-64 and does not unwrap SELF.
- `GameSession.cs` / `GameActivity.cs`: are bound to SharpEmu's managed runtime, SDL3 activity, and Android app architecture; they cannot be pasted into this Java/JNI app.
- `VulkanVideoPresenter.cs` and its partial files: a large PS5 graphics backend with dependencies on guest GPU command processing, resource tracking, shader translation, pipelines, synchronization, and platform-specific Vulkan behavior. It is not a standalone Mali renderer.

## Remaining engineering gates before game compatibility

1. Preserve ELF PT_LOAD segment boundaries and R/W/X flags; map guest segments with correct permissions instead of one flat RWX region.
2. Implement a real x86-64-to-ARM64 execution backend (FEXCore) and validate its Android ARM64 build independently.
3. Implement guest process/thread scheduling, TLS, synchronization, exceptions, and a safe syscall dispatch boundary.
4. Implement Orbis module loading, import resolution, relocations, and the required kernel/library HLE surface.
5. Implement the relevant package/filesystem loading path and SELF handling for legally obtained game data.
6. Implement the PS4 GPU command processor and shader/resource translation to Android Vulkan; device enumeration alone is not rendering.
7. Add audio, input, video output, and end-to-end tests using small homebrew/test ELFs before attempting commercial games.

## Upstream references

- SharpEmu source: https://github.com/sharpemu/sharpemu
- SharpEmu Android-oriented fork: https://github.com/nrdavi4-hash/sharpemu-arm64
- SharpEmu performance overlay reference: https://github.com/nrdavi4-hash/sharpemu-arm64/blob/main/src/SharpEmu.Libs/VideoOut/PerfOverlay.cs
- FEX: https://github.com/FEX-Emu/FEX
- Android Choreographer: https://developer.android.com/reference/android/view/Choreographer
- Android Debug.MemoryInfo: https://developer.android.com/reference/android/os/Debug.MemoryInfo
