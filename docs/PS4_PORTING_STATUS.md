# PS4 emulation: feasibility and porting plan

## Current project status

FEX-EMU-ANDROID is currently an Android ARM64 application scaffold for Linux x86-64 user-space translation. Box64 and Wine do not emulate a PlayStation 4.

A PS4 emulator must implement the Orbis OS environment, PS4 executable loading and linking, system libraries/HLE, memory management, threading, synchronization, file system, controllers, audio, and the PS4 graphics pipeline. A PS4 game package (.pkg) is a container; merely recognizing or extracting it does not make the game executable.

## Existing open-source reference

The upstream shadPS4 project describes itself as a PS4 emulator for Windows, Linux, macOS and FreeBSD. Its published platform list does not include Android or ARM64 Android. It is therefore a reference implementation, not a drop-in Android library.

- https://github.com/shadps4-emu/shadPS4
- https://github.com/shadps4-emu/shadPS4/wiki
- https://github.com/shadps4-compatibility/shadps4-game-compatibility

## Why the current Box64/Wine stack is insufficient

- Box64 translates Linux x86-64 userspace instructions; it does not implement Orbis or PS4 hardware.
- Wine implements Windows APIs; PS4 games do not run through Wine.
- PRoot/rootfs is not a PS4 kernel or a PS4 system software implementation.
- The Mali-G57 Android Vulkan driver is not a drop-in replacement for the PS4 AMD GCN GPU interface.
- The current app has no PS4 ELF loader, Orbis HLE, PS4 GPU command processor, shader recompiler, or PS4 audio/input subsystem.

## Required engineering milestones

1. Create a separate PS4 emulator core target; keep it independent from Box64/Wine.
2. Evaluate upstream shadPS4 architecture and dependencies for an ARM64 port. Do not assume upstream x86-64 code builds or runs on Android unchanged.
3. Establish a native ARM64 CPU execution strategy and implement/port the PS4 guest ABI, loader and memory model.
4. Implement Orbis kernel and system-library HLE incrementally, with legal test homebrew and test binaries.
5. Port the graphics backend to Android Vulkan and implement the PS4 GPU command/shader translation required by the selected core.
6. Add audio, controller, storage, save-data and app lifecycle integration.
7. Validate each subsystem on actual ARM64 Android hardware before claiming compatibility.

## Hardware and performance constraints

The Galaxy A17 4G (Helio G99, Mali-G57 MC2) is a low-power mobile platform compared with the desktop systems targeted by current PS4 emulator projects. Even a successful ARM64 port would not imply playable performance. CPU translation, GPU feature gaps, memory bandwidth, thermal limits and game-specific compatibility are substantial constraints.

## Honest acceptance criteria

Do not label PS4 support as implemented until the project can:
- build an Android ARM64 APK;
- boot a documented PS4 test executable through the PS4 core (not Box64/Wine);
- pass loader, memory, kernel/HLE and graphics tests;
- render a frame through Android Vulkan;
- produce diagnostic logs and repeatable results on the target phone.

This document is a roadmap, not a claim that PS4 game execution has been implemented.


## Native Orbis groundwork (Android ARM64)

The native C++ target now contains:

- A bounded plain-ELF64 x86-64 image loader for unencrypted ET_EXEC/ET_DYN files.
- Segment validation and copy into a host-side guest-image buffer, including zero-filled BSS.
- A deliberately narrow RELA implementation: R_X86_64_RELATIVE with symbol index zero. Relocations requiring imported symbols are rejected rather than guessed.
- An Orbis HLE NID registry that allows explicit handlers to be registered. Unknown NIDs return an ENOSYS-style sentinel; no PS4 library functions are falsely claimed to exist.
- Vulkan physical-device and queue-family diagnostics for the Android driver.

Not implemented: SELF decryption/unpacking, PKG/PFS mounting, Orbis dynamic imports and library resolution, PS4 syscall semantics, x86-64 instruction execution/JIT, PS4 GPU command processing, GCN shader translation, audio, threading ABI, or game compatibility. The ELF loader creates a bounded image buffer only; it does not transfer control to guest code.

The existing Vulkan diagnostic only identifies the Android Vulkan device and queues. It is not a PS4 GCN-to-Vulkan translator. The Galaxy A17 Mali-G57 MC2 must be tested on-device; CI compilation is not a compatibility test.


## 2.0.0-alpha: implementation gates

This alpha is a development milestone, not a claim of PS4 game compatibility. Work is divided into independently testable gates:

| Gate | Required implementation | Acceptance test |
|---|---|---|
| A — FEXCore execution | Real context/thread ownership, guest memory mapping, x86-64 initial CPU state, syscall provider, signal/fault routing, thread teardown | Run a minimal legal x86-64 test ELF and verify its exit status and trace through FEXCore (not the fallback interpreter) |
| B — ELF/SELF boundary | Robust ELF segments, relocations, TLS and module metadata; SELF format inspection and explicit protected-payload rejection unless a legitimate loader path is available | Loader tests for valid/invalid ELF and SELF metadata; no false success for protected SELF |
| C — Orbis runtime | Module registry/linker, NID resolution, syscall dispatch, process/thread lifecycle, synchronization and incremental HLE services | Homebrew-style test executable calls implemented services and receives deterministic results |
| D — Vulkan host renderer | Native Android Vulkan device, resource manager, command validation, synchronization and test shaders | Render known test patterns on Mali and compare expected output |
| E — PS4 graphics translation | GCN command processor, shader translation and Orbis graphics integration | A documented graphics test from the guest produces a frame on Android Vulkan |
| F — Sonic Mania boot trace | End-to-end launch with structured stage logging and first-failure reporting | Record the exact last successful stage and error; only call it booted if guest execution reaches the title/runtime |

### Current alpha truth table

- FEXCore wrapper: present; launch path is not connected and reports `FEX_NOT_CONNECTED`.
- Plain ELF64: bounded experimental loader; no complete PS4 dynamic linker or TLS.
- SELF: not executed; protected payload is not decrypted or bypassed.
- Orbis: NID registration scaffold only; real kernel and system-library coverage is missing.
- Vulkan: host device/queue diagnostics and buffer-pool infrastructure only; no GCN-to-Vulkan translation.
- Sonic Mania: no valid end-to-end boot result exists yet.

### Required reporting rule

Every test report must identify the input type, stage entered, stage completed, first failing operation, error code/message, device/ABI, and whether execution used FEXCore or the experimental interpreter. A UI screen opening, PKG metadata read, ELF parse, or successful APK build must never be reported as a successful game boot.
