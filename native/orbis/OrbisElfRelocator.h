#pragma once

#include <cstddef>
#include <cstdint>
#include <elf.h>
#include <functional>
#include <string>
#include <vector>

namespace OrbisElfRelocator {

// Applies a deliberately limited set of x86-64 ELF64 RELA relocations to an
// already mapped, writable guest image. This is not an ELF loader or Orbis ABI.
using SymbolResolver = std::function<bool(std::uint32_t symbolIndex,
                                          std::uint64_t& guestAddress,
                                          std::string& error)>;

struct RelocationResult {
    std::size_t applied = 0;
};

// imageVaddr is the guest virtual address represented by image[0].
// loadBias is B in the ELF ABI: runtime address = B + ELF virtual address.
// SymbolResolver must return an already-relocated guest runtime address.
bool applyRela(std::uint8_t* image, std::size_t imageSize,
               std::uint64_t imageVaddr, std::uint64_t loadBias,
               const std::vector<Elf64_Rela>& relocations,
               const SymbolResolver& resolveSymbol,
               RelocationResult& result, std::string& error,
               std::size_t maxRelocations = 1000000);

} // namespace OrbisElfRelocator
