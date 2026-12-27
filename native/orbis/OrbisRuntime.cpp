#include "OrbisRuntime.h"

#include <elf.h>
#include <cerrno>
#include <cstdint>
#include <limits>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace OrbisRuntime {
namespace {

bool readExact(int fd, void* destination, std::size_t size, std::uint64_t offset) {
    auto* out = static_cast<unsigned char*>(destination);
    std::size_t done = 0;
    while (done < size) {
        const auto position = offset + done;
        if (position > static_cast<std::uint64_t>(std::numeric_limits<off_t>::max())) return false;
        const ssize_t count = pread(fd, out + done, size - done, static_cast<off_t>(position));
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return false;
        done += static_cast<std::size_t>(count);
    }
    return true;
}

bool rangeInside(std::uint64_t offset, std::uint64_t length, std::uint64_t total) {
    return offset <= total && length <= total - offset;
}

const char* elfTypeName(std::uint16_t type) {
    switch (type) {
        case ET_EXEC: return "ET_EXEC";
        case ET_DYN: return "ET_DYN";
        case 0xFE00: return "ET_SCE_EXEC";
        case 0xFE10: return "ET_SCE_EXEC_ASLR";
        case 0xFE18: return "ET_SCE_DYNAMIC";
        default: return "ELF type desconhecido";
    }
}

} // namespace

std::string diagnostics() {
    return "Orbis C++: pré-validação ELF64 e loader limitado de ELF simples disponíveis; "
           "RELA relativa sem símbolos suportada; SELF, imports, HLE PS4 e execução x86-64 ainda não implementados.";
}

std::string inspectExecutableFd(int fd) {
    if (fd < 0) return "Descritor de arquivo inválido.";

    struct stat info {};
    if (fstat(fd, &info) != 0 || !S_ISREG(info.st_mode)) {
        return "Não foi possível validar um arquivo regular.";
    }
    if (info.st_size < static_cast<off_t>(sizeof(Elf64_Ehdr))) {
        return "Arquivo pequeno demais para um cabeçalho ELF64.";
    }

    Elf64_Ehdr header {};
    if (!readExact(fd, &header, sizeof(header), 0)) {
        return "Falha ao ler o cabeçalho ELF64.";
    }
    if (header.e_ident[EI_MAG0] != ELFMAG0 ||
        header.e_ident[EI_MAG1] != ELFMAG1 ||
        header.e_ident[EI_MAG2] != ELFMAG2 ||
        header.e_ident[EI_MAG3] != ELFMAG3) {
        return "Não é um ELF simples. SELF/PKG não é desembrulhado por este verificador.";
    }
    if (header.e_ident[EI_CLASS] != ELFCLASS64 ||
        header.e_ident[EI_DATA] != ELFDATA2LSB) {
        return "Formato incompatível: esperado ELF64 little-endian.";
    }
    if (header.e_machine != EM_X86_64) {
        return "Arquitetura incompatível: esperado x86-64.";
    }
    if (header.e_ehsize < sizeof(Elf64_Ehdr) ||
        header.e_phentsize < sizeof(Elf64_Phdr) ||
        header.e_phnum == 0 || header.e_phnum > 1024) {
        return "Cabeçalho ou tabela de program headers inválida.";
    }

    const std::uint64_t fileSize = static_cast<std::uint64_t>(info.st_size);
    const std::uint64_t tableSize =
        static_cast<std::uint64_t>(header.e_phentsize) * header.e_phnum;
    if (!rangeInside(header.e_phoff, tableSize, fileSize)) {
        return "Tabela de program headers está fora dos limites do arquivo.";
    }

    std::uint32_t loadSegments = 0;
    for (std::uint16_t index = 0; index < header.e_phnum; ++index) {
        const std::uint64_t offset = header.e_phoff +
            static_cast<std::uint64_t>(index) * header.e_phentsize;
        Elf64_Phdr program {};
        if (!readExact(fd, &program, sizeof(program), offset)) {
            return "Falha ao ler um program header.";
        }
        if (program.p_type != PT_LOAD) continue;
        if (program.p_memsz < program.p_filesz ||
            !rangeInside(program.p_offset, program.p_filesz, fileSize) ||
            program.p_vaddr > std::numeric_limits<std::uint64_t>::max() - program.p_memsz) {
            return "Segmento PT_LOAD inválido ou fora dos limites.";
        }
        ++loadSegments;
    }

    if (loadSegments == 0) return "ELF sem segmentos PT_LOAD.";

    std::ostringstream output;
    output << "Pré-validação nativa Orbis: aprovada"
           << "\nFormato: ELF64 little-endian"
           << "\nArquitetura: x86-64"
           << "\nTipo: " << elfTypeName(header.e_type)
           << "\nEntry point: 0x" << std::hex << header.e_entry << std::dec
           << "\nProgram headers: " << header.e_phnum
           << " | PT_LOAD: " << loadSegments
           << "\nAinda não executável: loader, imports, relocations, syscalls Orbis e HLE ausentes.";
    return output.str();
}

} // namespace OrbisRuntime
