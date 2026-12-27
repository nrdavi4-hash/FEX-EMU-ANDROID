#include "FexManager.h"

#include <dlfcn.h>

#ifdef FEXCORE_RUNTIME_LINKED
#include "FexPlatform.h"
#endif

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

bool initializeContext() {
#ifdef FEXCORE_RUNTIME_LINKED
    return isLibraryAvailable() && FexPlatform::initializeContext();
#else
    return false;
#endif
}

bool isContextInitialized() {
#ifdef FEXCORE_RUNTIME_LINKED
    return FexPlatform::isContextInitialized();
#else
    return false;
#endif
}

bool isApiAvailable() {
    // Context initialization is not guest execution. Keep this false until
    // FexThread owns a real guest CPUState, mapped executable memory, and
    // validated syscall/signal handling.
    return false;
}

std::string status() {
    if (!isLibraryAvailable()) {
        return "FEXCore: libFEXCore.so não está empacotada para esta ABI; "
               "backend FEX indisponível.";
    }

#ifdef FEXCORE_RUNTIME_LINKED
    if (isContextInitialized()) {
        return FexPlatform::diagnostics();
    }
    return "FEXCore: biblioteca e wrapper encontrados. Contexto ainda não "
           "inicializado; execução de código convidado permanece desativada.";
#else
    return "FEXCore: biblioteca encontrada, mas o wrapper de contexto não foi "
           "compilado para esta build.";
#endif
}

} // namespace FexManager
