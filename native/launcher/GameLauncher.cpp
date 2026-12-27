#include "GameLauncher.h"
#include "OrbisElfLoader.h"
#include "OrbisRuntime.h"
#include "Box64Manager.h"
#include "FexManager.h"
#include "VulkanRenderer.h"
#include "OrbisProcessManager.h"
#include <array>
#include <cerrno>
#include <cstdint>
#include <sstream>
#include <string>
#include <sys/utsname.h>
#include <unistd.h>

namespace GameLauncher {
namespace {
bool readMagic(int fd, std::array<unsigned char, 4>& magic) {
    std::size_t done = 0;
    while (done < magic.size()) {
        const ssize_t n = pread(fd, magic.data() + done, magic.size() - done,
                                static_cast<off_t>(done));
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return false;
        done += static_cast<std::size_t>(n);
    }
    return true;
}
std::string hardwareReport() {
    struct utsname info {};
    std::ostringstream out;
    if (uname(&info) == 0) out << "CPU/host ABI: " << info.machine << "\n";
    else out << "CPU/host ABI: indisponível\n";
    out << "Box64: " << Box64Manager::status() << "\n";
    out << "FEX: " << FexManager::status() << "\n";
    out << "GPU/Vulkan: " << VulkanRenderer::diagnostics() << "\n";
    return out.str();
}
}
std::string prepareFileDescriptor(int fd) {
    if (fd < 0) return "ERRO: descritor de arquivo inválido.";
    std::array<unsigned char, 4> magic{};
    if (!readMagic(fd, magic))
        return "ERRO: arquivo não pôde ser lido ou não permite leitura aleatória.";

    std::ostringstream out;
    out << "GAME LAUNCHER → ORBIS RUNTIME\n" << hardwareReport() << "\n";
    // PS4 PKG magic: bytes 7F 43 4E 54.
    if (magic[0] == 0x7f && magic[1] == 'C' && magic[2] == 'N' && magic[3] == 'T') {
        out << "FORMATO: PKG PS4 reconhecido.\n";
        out << "RESULTADO: execução ainda não disponível. O aplicativo não monta "
               "o conteúdo PFS nem disponibiliza o executável Orbis ao runtime.\n";
        out << "PENDÊNCIAS: staging PFS, módulos Orbis/HLE, CPU guest x86-64 "
               "e tradutor gráfico PS4.\n" << OrbisRuntime::diagnostics();
        return out.str();
    }
    // SELF is classified, never decrypted or unwrapped here.
    if (magic[0] == 0x4f && magic[1] == 0x15 && magic[2] == 0x3d && magic[3] == 0x1d) {
        out << "FORMATO: contêiner SELF detectado.\n";
        out << "RESULTADO: não carregado. Este launcher não descriptografa "
               "nem remove proteção.\n";
        return out.str();
    }

    OrbisElfLoader::LoadedImage image;
    std::string error;
    if (!OrbisElfLoader::loadPlainElf64(fd, image, error, 128ULL * 1024ULL * 1024ULL)) {
        out << "FORMATO: não aceito pelo loader ELF atual.\nMOTIVO: " << error << "\n";
        out << "O loader atual aceita somente ELF64 x86-64 simples ET_EXEC/ET_DYN.\n";
        return out.str();
    }
    out << "ELF CARREGADO PARA PROCESSO DE TESTE\n";
    out << "Base convidada: 0x" << std::hex << image.guestBase << "\n";
    out << "Entry point: 0x" << image.entryPoint << std::dec << "\n";
    out << "Segmentos PT_LOAD: " << image.loadSegments << "\n";
    out << "Relocations RELATIVE aplicadas: " << image.appliedRelocations << "\n";
    const auto process = OrbisProcessManager::runPlainElf(std::move(image), 100000);
    out << "Processo convidado: " << process.processId << " | estado: " << process.state << "\n";
    out << "Instruções executadas: " << process.instructions << "\n";
    out << "RIP final: 0x" << std::hex << process.finalRip << std::dec << "\n";
    out << "Resultado: " << process.detail << "\n";
    out << OrbisProcessManager::diagnostics() << "\n";
    out << "LIMITAÇÃO: interpretador experimental de instruções básicas; não executa jogos PS4, "
           "não implementa syscalls Orbis nem SIMD/JIT.\n";
    return out.str();
}
}
