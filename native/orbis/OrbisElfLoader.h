#pragma once

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace OrbisElfLoader {

// Loads an unencrypted, plain ELF64 x86-64 image into a bounded host-side
// guest-image buffer. This is NOT a SELF decryptor and does not execute code.
struct LoadedSegment {
    std::uint64_t guestAddress = 0;
    std::size_t memoryOffset = 0;
    std::size_t memorySize = 0;
    std::uint8_t permissions = 0;
};

struct LoadedImage {
    std::uint64_t guestBase = 0;
    std::uint64_t loadBias = 0;
    std::uint64_t entryPoint = 0;
    std::vector<std::uint8_t> memory;
    std::uint32_t loadSegments = 0;
    std::vector<LoadedSegment> segments;
    std::uint32_t appliedRelocations = 0;
};

bool loadPlainElf64(int fd, LoadedImage& output, std::string& error,
                    std::uint64_t maxImageBytes = 256ULL * 1024ULL * 1024ULL);

} // namespace OrbisElfLoader
