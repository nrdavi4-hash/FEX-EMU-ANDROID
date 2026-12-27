#include "OrbisElfLoader.h"

#include <elf.h>
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <limits>
#include <sys/stat.h>
#include <unistd.h>

namespace OrbisElfLoader {
namespace {
bool readAt(int fd, void* dst, std::size_t size, std::uint64_t offset) {
    auto* out = static_cast<unsigned char*>(dst);
    std::size_t done = 0;
    while (done < size) {
        if (offset > static_cast<std::uint64_t>(std::numeric_limits<off_t>::max()) - done) return false;
        const ssize_t n = pread(fd, out + done, size - done, static_cast<off_t>(offset + done));
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return false;
        done += static_cast<std::size_t>(n);
    }
    return true;
}
bool inside(std::uint64_t off, std::uint64_t len, std::uint64_t total) {
    return off <= total && len <= total - off;
}
bool translate(const LoadedImage& image, std::uint64_t address, std::uint64_t size,
               std::size_t& offset) {
    if (address < image.guestBase) return false;
    const std::uint64_t relative = address - image.guestBase;
    if (relative > image.memory.size() || size > image.memory.size() - relative) return false;
    offset = static_cast<std::size_t>(relative);
    return true;
}
}

bool loadPlainElf64(int fd, LoadedImage& output, std::string& error,
                    std::uint64_t maxImageBytes) {
    output = {};
    error.clear();
    struct stat st{};
    if (fd < 0 || fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < static_cast<off_t>(sizeof(Elf64_Ehdr))) {
        error = "Arquivo inválido ou menor que um cabeçalho ELF64.";
        return false;
    }
    const auto fileSize = static_cast<std::uint64_t>(st.st_size);
    Elf64_Ehdr eh{};
    if (!readAt(fd, &eh, sizeof(eh), 0) ||
        std::memcmp(eh.e_ident, ELFMAG, SELFMAG) != 0 ||
        eh.e_ident[EI_CLASS] != ELFCLASS64 || eh.e_ident[EI_DATA] != ELFDATA2LSB ||
        eh.e_machine != EM_X86_64) {
        error = "Esperado ELF64 little-endian x86-64 sem camada SELF.";
        return false;
    }
    if ((eh.e_type != ET_EXEC && eh.e_type != ET_DYN) ||
        eh.e_ehsize < sizeof(Elf64_Ehdr) || eh.e_phentsize < sizeof(Elf64_Phdr) ||
        eh.e_phnum == 0 || eh.e_phnum > 1024) {
        error = "Tipo ELF ou tabela de program headers não suportada.";
        return false;
    }
    const std::uint64_t phBytes = static_cast<std::uint64_t>(eh.e_phentsize) * eh.e_phnum;
    if (!inside(eh.e_phoff, phBytes, fileSize)) {
        error = "Tabela de program headers fora do arquivo.";
        return false;
    }
    std::vector<Elf64_Phdr> phdrs(eh.e_phnum);
    std::uint64_t minVaddr = std::numeric_limits<std::uint64_t>::max();
    std::uint64_t maxVaddr = 0;
    for (std::uint16_t i = 0; i < eh.e_phnum; ++i) {
        Elf64_Phdr p{};
        if (!readAt(fd, &p, sizeof(p), eh.e_phoff + static_cast<std::uint64_t>(i) * eh.e_phentsize)) {
            error = "Falha ao ler program header.";
            return false;
        }
        phdrs[i] = p;
        if (p.p_type != PT_LOAD) continue;
        if (p.p_memsz < p.p_filesz || !inside(p.p_offset, p.p_filesz, fileSize) ||
            p.p_vaddr > std::numeric_limits<std::uint64_t>::max() - p.p_memsz) {
            error = "Segmento PT_LOAD inválido.";
            return false;
        }
        if (p.p_memsz == 0) continue;
        minVaddr = std::min(minVaddr, static_cast<std::uint64_t>(p.p_vaddr));
        maxVaddr = std::max(maxVaddr, static_cast<std::uint64_t>(p.p_vaddr + p.p_memsz));
    }
    if (minVaddr == std::numeric_limits<std::uint64_t>::max() || maxVaddr <= minVaddr ||
        maxVaddr - minVaddr > maxImageBytes || maxVaddr - minVaddr > std::numeric_limits<std::size_t>::max()) {
        error = "Imagem ELF vazia ou excede o limite de memória configurado.";
        return false;
    }

    // ET_DYN receives a deterministic guest base; ET_EXEC preserves its virtual base.
    constexpr std::uint64_t pieBase = 0x10000000ULL;
    const std::uint64_t bias = eh.e_type == ET_DYN ? pieBase : 0;
    if (minVaddr > std::numeric_limits<std::uint64_t>::max() - bias ||
        eh.e_entry > std::numeric_limits<std::uint64_t>::max() - bias) {
        error = "Overflow no endereço virtual ELF.";
        return false;
    }
    output.loadBias = bias;
    output.guestBase = minVaddr + bias;
    output.entryPoint = eh.e_entry + bias;
    if (maxVaddr > std::numeric_limits<std::uint64_t>::max() - bias) {
        error = "Overflow no limite superior dos segmentos ELF.";
        return false;
    }
    output.memory.assign(static_cast<std::size_t>(maxVaddr - minVaddr), 0);

    for (const auto& p : phdrs) {
        if (p.p_type != PT_LOAD || p.p_memsz == 0) continue;
        if (p.p_vaddr > std::numeric_limits<std::uint64_t>::max() - bias ||
            p.p_memsz > std::numeric_limits<std::size_t>::max()) {
            output = {};
            error = "Endereço ou tamanho de segmento ELF não representável.";
            return false;
        }
        const std::size_t destination = static_cast<std::size_t>(p.p_vaddr - minVaddr);
        std::uint8_t permissions = 0;
        if (p.p_flags & PF_R) permissions |= 1;
        if (p.p_flags & PF_W) permissions |= 2;
        if (p.p_flags & PF_X) permissions |= 4;
        if (permissions == 0) {
            output = {};
            error = "Segmento PT_LOAD sem permissões R/W/X.";
            return false;
        }
        output.segments.push_back(LoadedSegment{
            static_cast<std::uint64_t>(p.p_vaddr) + bias,
            destination,
            static_cast<std::size_t>(p.p_memsz),
            permissions
        });
        if (p.p_filesz && !readAt(fd, output.memory.data() + destination,
                                  static_cast<std::size_t>(p.p_filesz), p.p_offset)) {
            output = {};
            error = "Falha ao copiar segmento ELF para a imagem de convidado.";
            return false;
        }
        ++output.loadSegments;
    }

    // Apply only symbol-independent RELA relocations. Imports need Orbis HLE/linker.
    for (const auto& p : phdrs) {
        if (p.p_type != PT_DYNAMIC || p.p_filesz < sizeof(Elf64_Dyn) ||
            p.p_filesz > 1024 * 1024 || !inside(p.p_offset, p.p_filesz, fileSize)) continue;
        std::vector<Elf64_Dyn> dyn(static_cast<std::size_t>(p.p_filesz / sizeof(Elf64_Dyn)));
        if (!readAt(fd, dyn.data(), dyn.size() * sizeof(Elf64_Dyn), p.p_offset)) {
            output = {};
            error = "Falha ao ler PT_DYNAMIC.";
            return false;
        }
        std::uint64_t relaAddr = 0, relaSize = 0, relaEnt = sizeof(Elf64_Rela);
        for (const auto& d : dyn) {
            if (d.d_tag == DT_NULL) break;
            if (d.d_tag == DT_RELA) relaAddr = d.d_un.d_ptr;
            else if (d.d_tag == DT_RELASZ) relaSize = d.d_un.d_val;
            else if (d.d_tag == DT_RELAENT) relaEnt = d.d_un.d_val;
        }
        if (!relaSize) continue;
        std::size_t relaOffset = 0;
        if (relaEnt != sizeof(Elf64_Rela) || relaSize % sizeof(Elf64_Rela) ||
            !translate(output, relaAddr + bias, relaSize, relaOffset)) {
            output = {};
            error = "Tabela RELA inválida ou fora da imagem.";
            return false;
        }
        const auto count = static_cast<std::size_t>(relaSize / sizeof(Elf64_Rela));
        for (std::size_t i = 0; i < count; ++i) {
            Elf64_Rela rela{};
            std::memcpy(&rela, output.memory.data() + relaOffset + i * sizeof(rela), sizeof(rela));
            const auto type = ELF64_R_TYPE(rela.r_info);
            const auto symbol = ELF64_R_SYM(rela.r_info);
            if (type == R_X86_64_NONE) continue;
            if (type != R_X86_64_RELATIVE || symbol != 0) {
                output = {};
                error = "Relocation requer resolução de símbolo/ABI Orbis e não pode ser aplicada nesta etapa.";
                return false;
            }
            std::size_t target = 0;
            if (!translate(output, rela.r_offset + bias, sizeof(std::uint64_t), target)) {
                output = {};
                error = "Destino da relocation fora da imagem.";
                return false;
            }
            const std::uint64_t value = output.loadBias + static_cast<std::uint64_t>(rela.r_addend);
            std::memcpy(output.memory.data() + target, &value, sizeof(value));
            ++output.appliedRelocations;
        }
    }
    return true;
}

} // namespace OrbisElfLoader
