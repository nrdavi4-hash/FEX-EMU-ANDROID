#include "Box64Manager.h"

#include <cstdlib>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace {
bool isExecutableFile(const char* path) {
    return path != nullptr && path[0] != '\0' && access(path, X_OK) == 0;
}

bool isDirectory(const char* path) {
    if (path == nullptr || path[0] == '\0') return false;
    struct stat info {};
    return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}
}

namespace Box64Manager {

std::string status() {
    const char* box64 = std::getenv("FEXEMU_BOX64");
    const char* rootfs = std::getenv("FEXEMU_ROOTFS");

    if (!isExecutableFile(box64)) {
        return "Não configurado: defina FEXEMU_BOX64 para o executável Box64 (permissão de execução necessária).";
    }
    if (!isDirectory(rootfs)) {
        return "Box64 encontrado, mas rootfs ausente: defina FEXEMU_ROOTFS para a raiz Linux ARM64.";
    }
    return "Arquivos Box64 e rootfs encontrados. Runtime ainda não inicia jogos: PRoot/ambiente Linux, bibliotecas e launcher precisam ser integrados.";
}

bool isConfigured() {
    return isExecutableFile(std::getenv("FEXEMU_BOX64")) &&
           isDirectory(std::getenv("FEXEMU_ROOTFS"));
}

}
