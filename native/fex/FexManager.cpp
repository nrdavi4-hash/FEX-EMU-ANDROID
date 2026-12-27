#include "FexManager.h"

#include <dlfcn.h>

namespace FexManager {
namespace {
constexpr const char* kLibraryName = "libFEXCore.so";
// FEXCore::Context::Context::CreateNewContext(HostFeatures const&)
constexpr const char* kCreateContextSymbol =
    "_ZN7FEXCore7Context7Context15CreateNewContextERKNS_12HostFeaturesE";
}

bool isApiAvailable() {
    void* library = dlopen(kLibraryName, RTLD_NOW | RTLD_LOCAL);
    if (library == nullptr) return false;

    const bool found = dlsym(library, kCreateContextSymbol) != nullptr;
    dlclose(library);
    return found;
}

std::string status() {
    void* library = dlopen(kLibraryName, RTLD_NOW | RTLD_LOCAL);
    if (library == nullptr) {
        return "FEXCore: libFEXCore.so não está empacotada no APK; backend x86-64 indisponível.";
    }

    const bool found = dlsym(library, kCreateContextSymbol) != nullptr;
    dlclose(library);

    if (!found) {
        return "FEXCore: biblioteca encontrada, mas API CreateNewContext não exportada; ABI incompatível.";
    }

    return "FEXCore: biblioteca e API pública detectadas; criação de contexto, memória convidada, syscalls e execução ainda não conectadas.";
}
} // namespace FexManager
