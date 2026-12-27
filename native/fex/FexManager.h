#pragma once

#include <string>

namespace FexManager {

// Detects a packaged FEXCore shared library. Detection is not execution.
bool isLibraryAvailable();

// Initializes the FEXCore context only. It does not enable guest execution.
bool initializeContext();
bool isContextInitialized();

// Full guest execution remains unavailable until memory, syscall, signal,
// thread-state and ELF entry integration are validated.
bool isApiAvailable();
std::string status();

} // namespace FexManager
