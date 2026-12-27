#pragma once
#include "GuestMemory.h"
#include <cstdint>
#include <string>
namespace X64Interpreter {
struct Result {
 enum class Reason { Halted, Returned, UnsupportedInstruction, MemoryFault, InstructionBudget };
 Reason reason=Reason::MemoryFault;
 std::uint64_t instructions=0, rip=0;
 std::string detail;
};
Result run(OrbisGuestMemory::AddressSpace& memory,std::uint64_t stackBase,
           std::size_t stackSize,std::uint64_t entry,std::uint64_t instructionBudget);
const char* reasonName(Result::Reason reason);
}
