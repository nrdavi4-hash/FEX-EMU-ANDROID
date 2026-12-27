#pragma once

#include <string>
#include <vector>

namespace GameExecution {

enum class Status {
    SUCCESS,
    FILE_NOT_FOUND,
    INVALID_EXECUTABLE,
    UNSUPPORTED_ARCHITECTURE,
    PERMISSION_DENIED,
    EXECUTION_FAILED
};

struct Result {
    Status status = Status::EXECUTION_FAILED;
    int exitCode = -1;
    std::string message;
};

Result execute(
    const std::string& executablePath,
    const std::vector<std::string>& arguments = {}
);

}
