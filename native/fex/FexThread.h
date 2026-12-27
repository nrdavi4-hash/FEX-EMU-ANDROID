#pragma once

#include <cstdint>
#include <string>

namespace FexThread {

struct RunResult {
    bool executed = false;
    std::uint64_t instructions = 0;
    std::string state;
    std::string detail;
};

// Explicitly reports unavailable until FEXCore's public context, thread,
// syscall, signal and memory callbacks are connected.
RunResult execute(std::uint64_t entryPoint, std::uint64_t stackPointer,
                  std::uint64_t instructionBudget);
std::string diagnostics();

} // namespace FexThread
