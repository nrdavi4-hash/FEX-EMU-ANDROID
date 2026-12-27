# SharpEmu component adaptation

This change adapts the buffer-reuse design from the user's SharpEmu ARM64 fork:

- Source: https://github.com/nrdavi4-hash/sharpemu-arm64
- Original file: `src/SharpEmu.Libs/VideoOut/VulkanHostBufferPool.cs`
- Original copyright: SharpEmu Emulator Project
- License: GPL-2.0-or-later
- License text: `LICENSES/GPL-2.0-or-later.txt`

## Ported component

`native/graphics/VulkanHostBufferPool.h/.cpp` is a C++ implementation using Vulkan C API handles. It:

- Reuses allocations by exact usage flags and capacity.
- Tracks buffer and device-memory handle pairs.
- Enforces a maximum cached-byte budget.
- Rejects unknown or mismatched returns.
- Calls the Vulkan destruction callback outside its mutex to avoid lock-order inversion.
- Destroys all tracked allocations during explicit disposal/destruction.

## Additional session-management adaptation

The process manager also uses a non-blocking single-session guard based on the session-lock pattern in SharpEmu ARM64's `src/SharpEmu.Android/GameSession.cs`. A second guest launch now returns `BUSY` rather than entering the same process harness concurrently. This is only a one-process guard; it is not an Orbis scheduler or multi-thread implementation.

## Important integration boundary

The current `VulkanRenderer.cpp` only creates a diagnostic Vulkan instance and enumerates physical devices. It does not create guest graphics buffers or a device-owned allocator. Therefore this pool is compiled into the native library as reusable infrastructure, but it is **not yet instantiated by the renderer**. It must be attached later to a real Vulkan device/memory allocator, with GPU-idle synchronization before disposal.

This component does not implement PS4 GCN/AGC command processing, shader translation, guest GPU virtual memory, or a PS4-to-Vulkan backend.

## License note

The adapted component retains its upstream copyright attribution and is distributed under GPL-2.0-or-later. The included license text is unmodified. This file-level notice does not silently relicense unrelated files in this repository.
