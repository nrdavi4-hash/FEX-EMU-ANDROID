#pragma once

#include <string>

namespace FexManager {

// Detects a packaged FEXCore shared library. Detection is not execution.
bool isLibraryAvailable();
bool isApiAvailable();
std::string status();

} // namespace FexManager
