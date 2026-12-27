# PKG reader, ELF inspection, and PS4 runtime status

## Implemented

### Read-only PS4 PKG metadata reader
`PkgMetadataReader.java` validates the PS4 PKG magic, bounds-checks the header and entry table, locates the `param.sfo` entry (when present and readable), and parses basic SFO values such as `TITLE` and `TITLE_ID`.

Safety and scope:
- Does not modify the source package.
- Does not decrypt encrypted package entries or the PFS image.
- Does not install packages.
- Does not extract game content.
- Does not launch games.
- Rejects invalid offsets, oversized entry tables, and out-of-range metadata.

### ELF64 preflight inspector
`OrbisElfInspector.java` checks a selected `.bin` file for a plain ELF64 little-endian x86-64 header and validates its program-header table and PT_LOAD file ranges.

This is structural inspection only. A PS4 executable may be wrapped in SELF and require additional processing. A file named `boot.bin` is not automatically a PS4 executable; its producer and exact format must be specified.

## Not implemented: Orbis loader and game execution

The project still has no working PS4 runtime. The ELF inspector does not:
- map guest segments into an emulated address space;
- apply PS4-specific relocations;
- load SELF containers;
- resolve Orbis imports or system libraries;
- implement the Orbis kernel/HLE and process/thread services;
- provide CPU translation for the guest code;
- translate PS4 AMD GPU command streams and shaders to Android Vulkan;
- provide PS4 audio, input, filesystem, and application services.

The existing Box64 and Wine scaffolding does not replace these components. Box64 is not a PS4 CPU/runtime emulator, and Wine does not implement Orbis.

## Required next milestones

1. Build unit tests with synthetic PKG and SFO fixtures, including malformed and truncated inputs.
2. Compare metadata parsing against independently verified, legally obtained test fixtures.
3. Specify the exact `boot.bin` producer and binary format before adding a loader for it.
4. Evaluate a real PS4 core's Android/ARM64 portability and its dependencies before attempting integration.
5. Implement and test Orbis loader, HLE, CPU and GPU backends as separate subsystems.
6. Enable a Play action only after a complete runtime can boot a known-compatible test title.

No PS4 game execution or device compatibility is claimed by the current build.
