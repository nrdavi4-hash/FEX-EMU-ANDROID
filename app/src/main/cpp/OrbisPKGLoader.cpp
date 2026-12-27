#include "OrbisPKGLoader.h"

#include <fstream>
#include <array>
#include <filesystem>

namespace OrbisPKG {

static uint32_t readBE32(const unsigned char* p) {
    return (uint32_t(p[0]) << 24) |
           (uint32_t(p[1]) << 16) |
           (uint32_t(p[2]) << 8)  |
            uint32_t(p[3]);
}

static uint64_t readBE64(const unsigned char* p) {
    return (uint64_t(readBE32(p)) << 32) |
            readBE32(p + 4);
}

PackageInfo inspect(const std::string& path) {
    PackageInfo result;
    result.path = path;

    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec)) {
        result.error = "Arquivo PKG não encontrado.";
        return result;
    }

    const uint64_t size = std::filesystem::file_size(path, ec);

    if (ec || size < 0x20) {
        result.error = "Arquivo incompleto ou inválido.";
        return result;
    }

    std::ifstream file(path, std::ios::binary);

    if (!file) {
        result.error = "Não foi possível abrir o PKG.";
        return result;
    }

    std::array<unsigned char, 0x20> header{};

    file.read(
        reinterpret_cast<char*>(header.data()),
        header.size()
    );

    if (!file || readBE32(header.data()) != 0x7F504B47) {
        result.error = "Assinatura PKG inválida.";
        return result;
    }

    result.type = readBE32(header.data() + 4);
    result.contentFlags = readBE32(header.data() + 8);
    result.fileSize = size;
    result.valid = true;
    result.error = "Cabeçalho PKG reconhecido. "
                   "Conteúdo ainda não carregado.";

    return result;
}

}
