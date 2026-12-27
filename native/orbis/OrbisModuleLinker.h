#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace OrbisModuleLinker {

// Metadata extracted from an ordinary, unencrypted ELF64 module.
// This does not parse SELF containers or execute module code.
struct ModuleInfo {
    std::string soname;
    std::vector<std::string> dependencies;
    std::vector<std::string> definedSymbols;
    std::vector<std::string> undefinedSymbols;
    bool hasSysvHash = false;
};

struct ExportAddress {
    std::string module;
    std::string symbol;
    std::uint64_t value = 0;
    std::uint8_t type = 0;
};

bool inspectPlainElf64(int fd, ModuleInfo& output, std::string& error,
                       std::uint32_t maxDynamicSymbols = 262144);

// Registers metadata only. Addresses remain guest virtual values and are not callable.
bool registerExports(const ModuleInfo& module,
                     const std::vector<ExportAddress>& exports,
                     std::string& error);

bool resolveExport(const std::string& moduleName, const std::string& symbolName,
                   ExportAddress& output);

void clearRegistry();

} // namespace OrbisModuleLinker
