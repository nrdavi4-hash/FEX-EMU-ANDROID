#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace OrbisElfLoader {

// Loads an unencrypted, plain ELF64 x86-64 image into a bounded host-side
// guest-image buffer. This is NOT a SELF decryptor and does not execute code.
struct LoadedImage {
    std::uint64_t guestBase = 0;
    std::uint64_t loadBias = 0;
    std::uint64_t entryPoint = 0;
    std::vector<std::uint8_t> memory;
    std::uint32_t loadSegments = 0;
    std::uint32_t appliedRelocations = 0;
};

bool loadPlainElf64(int fd, LoadedImage& output, std::string& error,
                    std::uint64_t maxImageBytes = 256ULL * 1024ULL * 1024ULL);

} // namespace OrbisElfLoader
