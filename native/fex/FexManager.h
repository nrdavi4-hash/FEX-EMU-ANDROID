#pragma once

#include <string>

namespace FexManager {

// Probes the packaged FEXCore shared library and its public context factory.
// This is a capability check only; it does not create a guest context or execute code.
bool isApiAvailable();
std::string status();

} // namespace FexManager
