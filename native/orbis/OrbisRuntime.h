#pragma once

#include <string>

namespace OrbisRuntime {

// Read-only native preflight for an already-open file descriptor.
// The caller owns fd. This function never maps or executes guest code.
std::string inspectExecutableFd(int fd);
std::string diagnostics();

} // namespace OrbisRuntime
