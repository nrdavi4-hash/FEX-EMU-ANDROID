#include "FexGuestMemory.h"

namespace FexGuestMemory {

bool Adapter::read(std::uint64_t address, void* output, std::size_t size) const {
    return output != nullptr &&
           addressSpace_.read(address, output, size, OrbisGuestMemory::Read);
}

bool Adapter::write(std::uint64_t address, const void* input, std::size_t size) {
    return input != nullptr && addressSpace_.write(address, input, size);
}

bool Adapter::executable(std::uint64_t address, std::size_t size) const {
    return addressSpace_.contains(address, size, OrbisGuestMemory::Execute);
}

} // namespace FexGuestMemory
