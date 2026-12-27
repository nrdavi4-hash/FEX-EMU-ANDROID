#include "FexManager.h"

#include <dlfcn.h>

namespace FexManager {
namespace {
constexpr const char* kLibraryName = "libFEXCore.so";
}

bool isLibraryAvailable() {
    void* library = dlopen(kLibraryName, RTLD_NOW | RTLD_LOCAL);
    if (library == nullptr) return false;
    dlclose(library);
    return true;
}

bool isApiAvailable() {
    // Do not hard-code a compiler-specific C++ mangled symbol. The upstream
    // FEXCore API is a C++ interface; a stable C ABI bridge is still required.
    return false;
}

std::string status() {
    void* library = dlopen(kLibraryName, RTLD_NOW | RTLD_LOCAL);
    if (library == nullptr) {
        return "FEXCore: libFEXCore.so não está empacotada para esta ABI; "
               "backend FEX indisponível.";
    }
    dlclose(library);
    return "FEXCore: biblioteca encontrada. API de contexto/thread ainda não "
           "foi conectada; isso não significa que código x86-64 possa executar.";
}

} // namespace FexManager
