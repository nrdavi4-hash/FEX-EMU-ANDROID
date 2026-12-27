#include "GameExecution.h"

#include <elf.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>

#include <cerrno>
#include <cstring>
#include <fstream>
#include <vector>

namespace GameExecution {

static Result error(Status status, const std::string& message) {
    Result result;
    result.status = status;
    result.message = message;
    return result;
}

static bool isValidElf(const std::string& path, uint16_t& machine) {
    std::ifstream file(path, std::ios::binary);

    if (!file)
        return false;

    unsigned char header[20] = {};

    file.read(
        reinterpret_cast<char*>(header),
        sizeof(header)
    );

    if (file.gcount() != sizeof(header))
        return false;

    if (header[0] != 0x7F ||
        header[1] != 'E' ||
        header[2] != 'L' ||
        header[3] != 'F')
        return false;

    if (header[4] != ELFCLASS64 ||
        header[5] != ELFDATA2LSB)
        return false;

    machine = static_cast<uint16_t>(
        header[18] | (header[19] << 8)
    );

    return true;
}

Result execute(
    const std::string& executablePath,
    const std::vector<std::string>& arguments
) {
    struct stat fileInfo {};

    if (stat(executablePath.c_str(), &fileInfo) != 0)
        return error(Status::FILE_NOT_FOUND,
                     "Executável não encontrado.");

    if (!S_ISREG(fileInfo.st_mode))
        return error(Status::INVALID_EXECUTABLE,
                     "O caminho não aponta para um arquivo.");

    uint16_t machine = 0;

    if (!isValidElf(executablePath, machine))
        return error(Status::INVALID_EXECUTABLE,
                     "Arquivo ELF64 inválido ou incompatível.");

#if defined(__aarch64__)
    constexpr uint16_t HOST_MACHINE = EM_AARCH64;
#elif defined(__x86_64__)
    constexpr uint16_t HOST_MACHINE = EM_X86_64;
#else
    return error(Status::UNSUPPORTED_ARCHITECTURE,
                 "Arquitetura do dispositivo não suportada.");
#endif

    if (machine != HOST_MACHINE)
        return error(Status::UNSUPPORTED_ARCHITECTURE,
                     "Arquitetura convidada detectada. "
                     "É necessário conectar o backend FEXCore.");

    if (access(executablePath.c_str(), X_OK) != 0)
        return error(Status::PERMISSION_DENIED,
                     "O sistema não permite executar este arquivo.");

    std::vector<std::string> storage;
    storage.push_back(executablePath);

    for (const auto& argument : arguments)
        storage.push_back(argument);

    std::vector<char*> argv;

    for (auto& item : storage)
        argv.push_back(item.data());

    argv.push_back(nullptr);

    pid_t pid = fork();

    if (pid < 0)
        return error(Status::EXECUTION_FAILED,
                     "Falha ao criar processo.");

    if (pid == 0) {
        execv(executablePath.c_str(), argv.data());
        _exit(127);
    }

    int waitStatus = 0;

    while (waitpid(pid, &waitStatus, 0) < 0) {
        if (errno == EINTR)
            continue;

        return error(Status::EXECUTION_FAILED,
                     "Falha ao aguardar o processo.");
    }

    Result result;
    result.status = Status::SUCCESS;

    if (WIFEXITED(waitStatus)) {
        result.exitCode = WEXITSTATUS(waitStatus);
        result.message = "Processo finalizado.";
    } else if (WIFSIGNALED(waitStatus)) {
        result.exitCode = -1;
        result.message = "Processo encerrado por sinal.";
    } else {
        result.status = Status::EXECUTION_FAILED;
        result.message = "Estado de execução inesperado.";
    }

    return result;
}

}
