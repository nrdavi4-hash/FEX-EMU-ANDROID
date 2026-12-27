#pragma once
#include "OrbisElfLoader.h"
#include <cstdint>
#include <string>
namespace OrbisProcessManager {
struct RunReport {
    std::uint64_t processId = 0;
    std::uint64_t instructions = 0;
    std::uint64_t finalRip = 0;
    std::string state;
    std::string detail;
};
RunReport runPlainElf(OrbisElfLoader::LoadedImage image, std::uint64_t instructionBudget);
std::string diagnostics();
}
