#include "OrbisElfRelocator.h"

#include <cstring>
#include <limits>

namespace OrbisElfRelocator {
namespace {

struct Patch {
    std::size_t offset;
    std::uint64_t value;
};

bool addSigned(std::uint64_t base, std::int64_t addend, std::uint64_t& value) {
    const __int128 sum = static_cast<__int128>(base) +
                         static_cast<__int128>(addend);
    if (sum < 0 || sum > static_cast<__int128>(
            std::numeric_limits<std::uint64_t>::max())) {
        return false;
    }
    value = static_cast<std::uint64_t>(sum);
    return true;
}

bool targetOffset(std::uint64_t target, std::uint64_t imageVaddr,
                  std::size_t imageSize, std::size_t& offset) {
    if (target < imageVaddr) return false;
    const std::uint64_t relative = target - imageVaddr;
    if (relative > imageSize || sizeof(std::uint64_t) > imageSize - relative) {
        return false;
    }
    offset = static_cast<std::size_t>(relative);
    return true;
}

} // namespace

bool applyRela(std::uint8_t* image, std::size_t imageSize,
               std::uint64_t imageVaddr, std::uint64_t loadBias,
               const std::vector<Elf64_Rela>& relocations,
               const SymbolResolver& resolveSymbol,
               RelocationResult& result, std::string& error,
               std::size_t maxRelocations) {
    result = {};
    error.clear();

    if (image == nullptr || imageSize == 0 || relocations.size() > maxRelocations) {
        error = "Imagem inválida ou quantidade de relocations acima do limite.";
        return false;
    }

    // Validate and calculate every write before mutating the guest image.
    std::vector<Patch> patches;
    patches.reserve(relocations.size());

    for (const auto& relocation : relocations) {
        const std::uint32_t type = ELF64_R_TYPE(relocation.r_info);
        const std::uint32_t symbolIndex = ELF64_R_SYM(relocation.r_info);
        std::size_t offset = 0;
        if (!targetOffset(relocation.r_offset, imageVaddr, imageSize, offset)) {
            error = "Destino de relocation fora da imagem mapeada.";
            return false;
        }

        std::uint64_t value = 0;
        switch (type) {
            case R_X86_64_RELATIVE:
                if (symbolIndex != 0 ||
                    !addSigned(loadBias, relocation.r_addend, value)) {
                    error = "R_X86_64_RELATIVE inválida ou com overflow.";
                    return false;
                }
                break;

            case R_X86_64_64: {
                if (symbolIndex == 0 || !resolveSymbol) {
                    error = "R_X86_64_64 requer resolvedor e índice de símbolo.";
                    return false;
                }
                std::uint64_t symbolAddress = 0;
                if (!resolveSymbol(symbolIndex, symbolAddress, error)) {
                    if (error.empty()) error = "Símbolo de R_X86_64_64 não resolvido.";
                    return false;
                }
                if (!addSigned(symbolAddress, relocation.r_addend, value)) {
                    error = "Overflow em R_X86_64_64.";
                    return false;
                }
                break;
            }

            case R_X86_64_GLOB_DAT:
            case R_X86_64_JUMP_SLOT: {
                if (symbolIndex == 0 || !resolveSymbol) {
                    error = "Relocation de símbolo requer resolvedor e índice válido.";
                    return false;
                }
                if (!resolveSymbol(symbolIndex, value, error)) {
                    if (error.empty()) error = "Símbolo de relocation não resolvido.";
                    return false;
                }
                break;
            }

            default:
                error = "Tipo de relocation x86-64 ainda não suportado: " +
                        std::to_string(type);
                return false;
        }

        patches.push_back({offset, value});
    }

    for (const auto& patch : patches) {
        std::memcpy(image + patch.offset, &patch.value, sizeof(patch.value));
    }
    result.applied = patches.size();
    return true;
}

} // namespace OrbisElfRelocator
