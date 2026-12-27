#pragma once

#include "GuestMemory.h"
#include <cstddef>
#include <cstdint>

namespace FexGuestMemory {

// Non-owning adapter over the emulator's existing guest address space.
// FEXCore integration must still provide its own fault/mapping callbacks.
class Adapter {
public:
    explicit Adapter(OrbisGuestMemory::AddressSpace& addressSpace)
        : addressSpace_(addressSpace) {}

    bool read(std::uint64_t address, void* output, std::size_t size) const;
    bool write(std::uint64_t address, const void* input, std::size_t size);
    bool executable(std::uint64_t address, std::size_t size = 1) const;

private:
    OrbisGuestMemory::AddressSpace& addressSpace_;
};

} // namespace FexGuestMemory
