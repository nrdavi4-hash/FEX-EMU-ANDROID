#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace OrbisGuestMemory {
enum Permission : std::uint8_t { Read=1, Write=2, Execute=4 };
struct Region {
    std::uint64_t base=0;
    std::vector<std::uint8_t> bytes;
    std::uint8_t permissions=0;
    std::uint64_t end() const { return base + bytes.size(); }
};
class AddressSpace {
public:
    bool map(std::uint64_t base, std::vector<std::uint8_t> bytes,
             std::uint8_t permissions, std::string& error);
    bool mapZeroed(std::uint64_t base, std::size_t size,
                   std::uint8_t permissions, std::string& error);
    bool read(std::uint64_t address, void* output, std::size_t size,
              std::uint8_t permission=Read) const;
    bool write(std::uint64_t address, const void* input, std::size_t size);
    bool contains(std::uint64_t address, std::size_t size,
                  std::uint8_t permission) const;
    void clear();
    std::size_t mappedBytes() const;
private:
    const Region* find(std::uint64_t address) const;
    Region* find(std::uint64_t address);
    std::vector<Region> regions_;
};
}
