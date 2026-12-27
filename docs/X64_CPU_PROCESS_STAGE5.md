# Stage 5 — x86-64 interpreter and guest process foundation

This stage adds a deliberately small, bounded x86-64 interpreter and a single-process test harness.

## Implemented subset

- Register-only MOV, XOR, ADD, SUB and CMP.
- Immediate MOV to general-purpose registers.
- NOP, PUSH/POP registers, RET, CALL, JMP, JZ/JNZ and HLT.
- SYSCALL is trapped and reported as unsupported; it is never forwarded to Android/Linux.
- Guest instruction budget prevents unbounded loops.
- Guest reads/writes are restricted to the loaded ELF image and a separate 1 MiB guest stack.
- A process ID and terminal state are reported by the process manager.

## Not implemented

This is not a PS4 CPU core and cannot run commercial PS4 games. It has no x86 decoder completeness, SIMD/MMX/SSE/AVX, x87, atomics, memory operands, page permissions, exceptions, signal handling, multi-thread scheduling, TLS, dynamic linker, Orbis syscalls, or JIT. The interpreter is a bring-up harness for tiny unprotected ELF test programs only.

The current loader remains limited to plain ELF64 x86-64 ET_EXEC/ET_DYN and a small RELATIVE relocation subset. PKG/PFS mounting and SELF processing are not part of this stage.

## Architecture note

FEXCore uses a decoded instruction/IR pipeline and an AArch64 JIT backend; a production-grade core should integrate FEXCore or build an equivalent full decoder/IR/JIT. This small interpreter is intentionally separate and does not claim to replace FEXCore.

References:
- FEXCore architecture: https://github.com/FEX-Emu/FEX/tree/main/FEXCore
- FEXCore README: https://github.com/FEX-Emu/FEX/blob/main/FEXCore/Readme.md
- FEX IR design: https://github.com/FEX-Emu/FEX/blob/main/FEXCore/docs/IR.md
