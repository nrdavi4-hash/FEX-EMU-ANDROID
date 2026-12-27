#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace X64Interpreter {
struct Result {
    enum class Reason { Halted, Returned, UnsupportedInstruction, MemoryFault, InstructionBudget };
    Reason reason = Reason::MemoryFault;
    std::uint64_t instructions = 0;
    std::uint64_t rip = 0;
    std::string detail;
};
Result run(std::vector<std::uint8_t>& image, std::uint64_t imageBase,
           std::vector<std::uint8_t>& stack, std::uint64_t stackBase,
           std::uint64_t entry, std::uint64_t instructionBudget);
const char* reasonName(Result::Reason reason);
}
