#include "FexThread.h"

namespace FexThread {

RunResult execute(std::uint64_t, std::uint64_t, std::uint64_t) {
    RunResult result;
    result.state = "FEX_NOT_CONNECTED";
    result.detail =
        "FEXCore ainda não possui contexto/thread, callbacks de memória, "
        "syscalls e sinalização conectados. Nenhuma instrução convidada foi executada.";
    return result;
}

std::string diagnostics() {
    return "FEX thread bridge: interface preparada; execução real desativada até "
           "a integração completa da API FEXCore.";
}

} // namespace FexThread
