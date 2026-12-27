#pragma once
#include <string>

namespace Box64Manager {
// Checks only whether the configured Box64 executable and Linux rootfs exist.
// This does not imply that process launch or game execution is implemented.
std::string status();
bool isConfigured();
}
