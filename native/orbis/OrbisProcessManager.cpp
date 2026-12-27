#include "OrbisProcessManager.h"
#include "X64Interpreter.h"
#include <atomic>
#include <mutex>
#include <sstream>
#include <vector>

namespace OrbisProcessManager {
namespace {
std::atomic<std::uint64_t> nextPid{1};
// Single-session guard adapted from SharpEmu ARM64 GameSession.cs.
std::mutex activeProcessMutex;
constexpr std::uint64_t StackBase=0x700000000000ULL;
constexpr std::size_t StackSize=1024*1024;
}
RunReport runPlainElf(OrbisElfLoader::LoadedImage image,std::uint64_t budget){
    RunReport report;
    std::unique_lock<std::mutex> sessionLock(activeProcessMutex, std::try_to_lock);
    if (!sessionLock.owns_lock()) {
        report.state = "BUSY";
        report.detail = "Já existe um processo convidado em execução.";
        return report;
    }
    report.processId=nextPid.fetch_add(1);
    if(image.memory.empty()||image.entryPoint<image.guestBase||
       image.entryPoint-image.guestBase>=image.memory.size()){
        report.state="REJECTED";report.detail="Imagem/entry point inválido";return report;
    }
    std::vector<std::uint8_t> stack(StackSize,0);
    const auto result=X64Interpreter::run(image.memory,image.guestBase,stack,StackBase,image.entryPoint,budget);
    report.instructions=result.instructions;report.finalRip=result.rip;
    report.state=X64Interpreter::reasonName(result.reason);report.detail=result.detail;
    return report;
}
std::string diagnostics(){
    return "Process manager: processo de teste isolado, 1 thread convidada, stack de 1 MiB e orçamento de instruções; scheduler Orbis, TLS, sinais, syscalls e threads múltiplas pendentes.";
}
}
