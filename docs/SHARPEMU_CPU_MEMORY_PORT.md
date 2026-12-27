# SharpEmu memory and CPU adaptation

This change ports two small architectural ideas from the user's SharpEmu ARM64 tree into the Android C++ runtime:

- `OrbisGuestMemory::AddressSpace`: sorted non-overlapping guest regions, bounded reads/writes, and Read/Write/Execute permission checks.
- `X64Flags`: x86-64 arithmetic and logic flag calculation for CF, PF, AF, ZF, SF, and OF.
- `X64Interpreter`: fetches instructions only from executable guest regions and accesses its stack through the same address space.
- `OrbisProcessManager`: maps the current plain-ELF image and a 1 MiB stack, then invokes the experimental interpreter.

## Scope and limitations

This is a bring-up milestone, not a playable PS4 runtime. The loader currently flattens PT_LOAD segments and the process manager maps that image as RWX; segment-specific ELF permissions and W^X transitions still need implementation. The interpreter supports only a small integer subset, register-only ModRM forms, basic branches/calls/stack operations, and intercepts SYSCALL as unsupported. It does not implement SIMD/SSE/AVX, atomics, thread scheduling, TLS, signals, Orbis syscalls/HLE, SELF decryption, PKG/PFS mounting, or PS4 GPU command processing.

The current GPU renderer remains Vulkan device discovery/diagnostics, not a GCN-to-Vulkan translator. A successful Android CI build confirms compilation only; it does not demonstrate that a commercial PS4 title can run on the Mali-G57.

## Upstream references

- User's SharpEmu ARM64 source: https://github.com/nrdavi4-hash/sharpemu-arm64
- SharpEmu's Android execution architecture reference: https://github.com/mircowuffwuff/sharpdroid
- FEXCore: https://github.com/FEX-Emu/FEX
