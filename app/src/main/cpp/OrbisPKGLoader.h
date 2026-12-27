#pragma once

#include <cstdint>
#include <string>

namespace OrbisPKG {

struct PackageInfo {
    bool valid = false;
    uint32_t type = 0;
    uint32_t contentFlags = 0;
    uint64_t fileSize = 0;
    std::string path;
    std::string error;
};

PackageInfo inspect(const std::string& path);

}
