#include "OrbisModuleLinker.h"

#include <elf.h>
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <limits>
#include <sys/stat.h>
#include <unistd.h>
#include <unordered_map>

namespace OrbisModuleLinker {
namespace {

struct Segment {
    std::uint64_t offset;
    std::uint64_t vaddr;
    std::uint64_t filesz;
};

std::unordered_map<std::string, ExportAddress> g_exports;

bool readAt(int fd, void* destination, std::size_t size, std::uint64_t offset) {
    auto* out = static_cast<unsigned char*>(destination);
    std::size_t done = 0;
    while (done < size) {
        if (offset > static_cast<std::uint64_t>(std::numeric_limits<off_t>::max()) - done) return false;
        const ssize_t count = pread(fd, out + done, size - done, static_cast<off_t>(offset + done));
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return false;
        done += static_cast<std::size_t>(count);
    }
    return true;
}

bool inside(std::uint64_t offset, std::uint64_t length, std::uint64_t total) {
    return offset <= total && length <= total - offset;
}

bool virtualToFile(const std::vector<Segment>& segments, std::uint64_t address,
                   std::uint64_t length, std::uint64_t& offset) {
    for (const auto& segment : segments) {
        if (address < segment.vaddr) continue;
        const std::uint64_t relative = address - segment.vaddr;
        if (inside(relative, length, segment.filesz) &&
            segment.offset <= std::numeric_limits<std::uint64_t>::max() - relative) {
            offset = segment.offset + relative;
            return true;
        }
    }
    return false;
}

bool readString(int fd, std::uint64_t tableOffset, std::uint64_t tableSize,
                std::uint64_t index, std::string& value) {
    value.clear();
    if (index >= tableSize) return false;
    const std::uint64_t remaining = tableSize - index;
    const std::size_t limit = static_cast<std::size_t>(std::min<std::uint64_t>(remaining, 4096));
    std::vector<char> bytes(limit);
    if (limit == 0 || !readAt(fd, bytes.data(), limit, tableOffset + index)) return false;
    const auto end = std::find(bytes.begin(), bytes.end(), '\0');
    if (end == bytes.end()) return false;
    value.assign(bytes.begin(), end);
    return true;
}

} // namespace

bool inspectPlainElf64(int fd, ModuleInfo& output, std::string& error,
                       std::uint32_t maxDynamicSymbols) {
    output = {};
    error.clear();
    struct stat info {};
    if (fd < 0 || fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) ||
        info.st_size < static_cast<off_t>(sizeof(Elf64_Ehdr))) {
        error = "Arquivo inválido para inspeção ELF.";
        return false;
    }
    const std::uint64_t fileSize = static_cast<std::uint64_t>(info.st_size);
    Elf64_Ehdr header {};
    if (!readAt(fd, &header, sizeof(header), 0) ||
        std::memcmp(header.e_ident, ELFMAG, SELFMAG) != 0 ||
        header.e_ident[EI_CLASS] != ELFCLASS64 ||
        header.e_ident[EI_DATA] != ELFDATA2LSB || header.e_machine != EM_X86_64 ||
        (header.e_type != ET_EXEC && header.e_type != ET_DYN) ||
        header.e_phentsize < sizeof(Elf64_Phdr) || header.e_phnum == 0 ||
        header.e_phnum > 1024) {
        error = "Esperado ELF64 little-endian x86-64 ET_EXEC/ET_DYN sem SELF.";
        return false;
    }
    const std::uint64_t tableBytes = static_cast<std::uint64_t>(header.e_phentsize) * header.e_phnum;
    if (!inside(header.e_phoff, tableBytes, fileSize)) {
        error = "Tabela de program headers fora do arquivo.";
        return false;
    }

    std::vector<Segment> loads;
    Elf64_Phdr dynamicHeader {};
    bool hasDynamic = false;
    for (std::uint16_t i = 0; i < header.e_phnum; ++i) {
        Elf64_Phdr ph {};
        const std::uint64_t at = header.e_phoff + static_cast<std::uint64_t>(i) * header.e_phentsize;
        if (!readAt(fd, &ph, sizeof(ph), at)) {
            error = "Falha ao ler program header.";
            return false;
        }
        if (ph.p_type == PT_LOAD) {
            if (ph.p_filesz > ph.p_memsz || !inside(ph.p_offset, ph.p_filesz, fileSize)) {
                error = "Segmento PT_LOAD inválido.";
                return false;
            }
            loads.push_back({ph.p_offset, ph.p_vaddr, ph.p_filesz});
        } else if (ph.p_type == PT_DYNAMIC) {
            if (hasDynamic || ph.p_filesz < sizeof(Elf64_Dyn) ||
                ph.p_filesz > 4ULL * 1024ULL * 1024ULL ||
                !inside(ph.p_offset, ph.p_filesz, fileSize)) {
                error = "Segmento PT_DYNAMIC inválido ou duplicado.";
                return false;
            }
            dynamicHeader = ph;
            hasDynamic = true;
        }
    }
    if (!hasDynamic || loads.empty()) {
        error = "Módulo sem PT_DYNAMIC ou PT_LOAD.";
        return false;
    }

    std::vector<Elf64_Dyn> dynamic(static_cast<std::size_t>(dynamicHeader.p_filesz / sizeof(Elf64_Dyn)));
    if (!readAt(fd, dynamic.data(), dynamic.size() * sizeof(Elf64_Dyn), dynamicHeader.p_offset)) {
        error = "Falha ao ler PT_DYNAMIC.";
        return false;
    }

    std::uint64_t strtabAddress = 0, strtabSize = 0, symtabAddress = 0;
    std::uint64_t hashAddress = 0, sonameIndex = std::numeric_limits<std::uint64_t>::max();
    std::uint64_t syment = sizeof(Elf64_Sym);
    std::vector<std::uint64_t> needed;
    bool terminated = false;
    for (const auto& entry : dynamic) {
        if (entry.d_tag == DT_NULL) { terminated = true; break; }
        switch (entry.d_tag) {
            case DT_STRTAB: strtabAddress = entry.d_un.d_ptr; break;
            case DT_STRSZ: strtabSize = entry.d_un.d_val; break;
            case DT_SYMTAB: symtabAddress = entry.d_un.d_ptr; break;
            case DT_SYMENT: syment = entry.d_un.d_val; break;
            case DT_HASH: hashAddress = entry.d_un.d_ptr; break;
            case DT_SONAME: sonameIndex = entry.d_un.d_val; break;
            case DT_NEEDED: needed.push_back(entry.d_un.d_val); break;
            default: break;
        }
    }
    if (!terminated || strtabAddress == 0 || strtabSize == 0 || strtabSize > 16ULL * 1024ULL * 1024ULL) {
        error = "Tabela dinâmica sem terminador ou string table inválida.";
        return false;
    }
    std::uint64_t strtabOffset = 0;
    if (!virtualToFile(loads, strtabAddress, strtabSize, strtabOffset) ||
        !inside(strtabOffset, strtabSize, fileSize)) {
        error = "DT_STRTAB não mapeia para bytes presentes no arquivo.";
        return false;
    }

    if (sonameIndex != std::numeric_limits<std::uint64_t>::max() &&
        !readString(fd, strtabOffset, strtabSize, sonameIndex, output.soname)) {
        error = "DT_SONAME aponta para uma string inválida.";
        return false;
    }
    for (const auto index : needed) {
        std::string name;
        if (!readString(fd, strtabOffset, strtabSize, index, name) || name.empty()) {
            error = "Entrada DT_NEEDED inválida.";
            output = {};
            return false;
        }
        output.dependencies.push_back(std::move(name));
    }

    if (hashAddress == 0 || symtabAddress == 0) return true;
    std::uint64_t hashOffset = 0, symtabOffset = 0;
    if (!virtualToFile(loads, hashAddress, 8, hashOffset) ||
        !virtualToFile(loads, symtabAddress, sizeof(Elf64_Sym), symtabOffset)) {
        error = "DT_HASH ou DT_SYMTAB não mapeia para o arquivo.";
        output = {};
        return false;
    }
    std::uint32_t hashHeader[2] {};
    if (!readAt(fd, hashHeader, sizeof(hashHeader), hashOffset)) {
        error = "Falha ao ler cabeçalho DT_HASH.";
        output = {};
        return false;
    }
    const std::uint32_t symbolCount = hashHeader[1];
    if (symbolCount > maxDynamicSymbols || syment != sizeof(Elf64_Sym) ||
        !inside(symtabOffset, static_cast<std::uint64_t>(symbolCount) * sizeof(Elf64_Sym), fileSize)) {
        error = "Tabela dinâmica de símbolos excede limites ou possui tamanho inválido.";
        output = {};
        return false;
    }
    output.hasSysvHash = true;
    for (std::uint32_t i = 0; i < symbolCount; ++i) {
        Elf64_Sym symbol {};
        if (!readAt(fd, &symbol, sizeof(symbol), symtabOffset + static_cast<std::uint64_t>(i) * sizeof(symbol))) {
            error = "Falha ao ler símbolo dinâmico.";
            output = {};
            return false;
        }
        if (symbol.st_name == 0) continue;
        std::string name;
        if (!readString(fd, strtabOffset, strtabSize, symbol.st_name, name) || name.empty()) {
            error = "Símbolo contém índice de string inválido.";
            output = {};
            return false;
        }
        const auto binding = ELF64_ST_BIND(symbol.st_info);
        const auto visibility = ELF64_ST_VISIBILITY(symbol.st_other);
        if ((binding != STB_GLOBAL && binding != STB_WEAK) ||
            (visibility != STV_DEFAULT && visibility != STV_PROTECTED)) continue;
        if (symbol.st_shndx == SHN_UNDEF) output.undefinedSymbols.push_back(name);
        else output.definedSymbols.push_back(name);
    }
    return true;
}

bool registerExports(const ModuleInfo& module,
                     const std::vector<ExportAddress>& exports,
                     std::string& error) {
    error.clear();
    const std::string moduleName = module.soname.empty() ? "anonymous-module" : module.soname;
    for (const auto& item : exports) {
        if (item.module != moduleName || item.value == 0 || item.symbol.empty()) {
            error = "Exportação inválida: módulo, símbolo ou endereço guest ausente.";
            return false;
        }
    }
    for (const auto& item : exports) {
        const std::string key = moduleName + "::" + item.symbol;
        if (g_exports.find(key) != g_exports.end()) {
            error = "Símbolo duplicado no registro: " + item.symbol;
            return false;
        }
    }
    for (const auto& item : exports) g_exports.emplace(moduleName + "::" + item.symbol, item);
    return true;
}

bool resolveExport(const std::string& moduleName, const std::string& symbolName,
                   ExportAddress& output) {
    const auto found = g_exports.find(moduleName + "::" + symbolName);
    if (found == g_exports.end()) return false;
    output = found->second;
    return true;
}

void clearRegistry() {
    g_exports.clear();
}

} // namespace OrbisModuleLinker
