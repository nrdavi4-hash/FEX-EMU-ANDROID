
# FEXCore Integration Status

## Project

FEX-EMU-ANDROID

## Objective

Integrate the FEXCore x86-64 to ARM64 translation
engine into the Android application.

## Current status

The project contains preliminary FEX integration
interfaces and an experimental ELF loading path.

The real FEXCore execution path is not yet validated.

## Implemented or prepared

- [x] Preliminary FEX runtime wrapper.
- [x] FEX manager interface.
- [x] Guest memory adapter prototype.
- [x] ELF x86-64 test source.
- [x] ELF build and architecture validation script.
- [ ] Real FEXCore context initialization.
- [ ] Android-compatible signal delegator.
- [ ] Syscall handler integration.
- [ ] Thunk handler integration.
- [ ] Host feature detection.
- [ ] Guest memory allocator integration.
- [ ] Real guest thread creation.
- [ ] Real guest instruction execution.
- [ ] Guest exit status validation.

## Required integration components

### 1. FEXCore Context

Create and initialize a valid FEXCore context using
the public API from the exact pinned FEXCore revision.

### 2. Signal Delegator

Implement the signal handling interface required
by the selected FEXCore revision.

### 3. Syscall Handler

Implement the required syscall handling interface.

Linux guest syscalls must not be assumed to behave
identically to Android host operations.

### 4. Thunk Handler

Provide the required thunk interface and ABI-compatible
implementations.

### 5. Guest Memory

Connect guest memory management to FEXCore's actual
allocator and memory fault handling mechanisms.

### 6. Guest Thread

Create a real FEXCore guest thread and execute the
test ELF through the public execution interface.

## Acceptance criteria

The FEXCore integration will only be considered
functional after all of the following tests pass:

1. FEXCore context initializes successfully.
2. Guest thread creation succeeds.
3. The x86-64 test ELF executes through FEXCore.
4. The guest exit syscall is handled correctly.
5. The guest returns exit code 0.
6. No experimental interpreter is used as a fallback
   for this test.
7. The result is reproducible in an Android build.

## Important limitations

Building the Android APK does not prove that FEXCore
executes guest instructions.

Building an ELF does not prove that FEXCore executes it.

Loading a PS4 PKG does not prove PS4 game compatibility.

FEXCore alone does not implement the PS4 Orbis operating
system, SELF loading, PKG mounting, or PS4 GPU translation.

Protected PS4 content requires legitimate platform
support and is outside this integration milestone.

## Current milestone

Milestone: FEXCore Android execution bridge.

Status: IN PROGRESS.

Next objective: implement the real FEXCore context,
callbacks, guest memory integration, and execution test
using the exact pinned upstream API.
