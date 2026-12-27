// SPDX-License-Identifier: MIT
#pragma once

#include <string>

namespace FexPlatform {

// Initializes only the pinned FEXCore context and its fail-closed platform
// callbacks. This does NOT load an ELF or enable guest execution.
bool initializeContext();
bool isContextInitialized() noexcept;
std::string diagnostics();

} // namespace FexPlatform
