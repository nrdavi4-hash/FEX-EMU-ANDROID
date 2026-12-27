#include "OrbisProcessManager.h"
#include "X64Interpreter.h"
#include "GuestMemory.h"
#include "FexManager.h"
#include "FexThread.h"

#include <atomic>
#include <mutex>
#include <utility>

namespace OrbisProcessManager {
namespace {
std::atomic<std::uint64_t> nextPid{1};
std::mutex activeProcessMutex;
constexpr std::uint64_t StackBase = 0x700000000000ULL;
constexpr std::size_t StackSize = 1024 * 1024;
}

RunReport runPlainElf(OrbisElfLoader::LoadedImage image, std::uint64_t budget) {
    RunReport report;
    std::unique_lock<std::mutex> sessionLock(activeProcessMutex, std::try_to_lock);
    if (!sessionLock.owns_lock()) {
        report.state = "BUSY";
        report.detail = "Já existe um processo convidado em execução.";
        return report;
    }

    report.processId = nextPid.fetch_add(1);
    if (image.memory.empty() || image.entryPoint < image.guestBase ||
        image.entryPoint - image.guestBase >= image.memory.size()) {
        report.state = "REJECTED";
        report.detail = "Imagem/entry point inválido.";
        return report;
    }

    OrbisGuestMemory::AddressSpace addressSpace;
    std::string error;
    bool entryIsExecutable = false;
    if (image.segments.empty()) {
        report.state = "REJECTED";
        report.detail = "ELF sem metadados de segmentos PT_LOAD.";
        return report;
    }
    for (const auto& segment : image.segments) {
        if (segment.memorySize == 0 ||
            segment.memoryOffset > image.memory.size() ||
            segment.memorySize > image.memory.size() - segment.memoryOffset) {
            report.state = "REJECTED";
            report.detail = "Metadados de segmento ELF fora dos limites da imagem.";
            return report;
        }
        if ((segment.permissions & OrbisGuestMemory::Execute) != 0 &&
            image.entryPoint >= segment.guestAddress &&
            image.entryPoint - segment.guestAddress < segment.memorySize) {
            entryIsExecutable = true;
        }
        std::vector<std::uint8_t> bytes(
            image.memory.begin() + static_cast<std::ptrdiff_t>(segment.memoryOffset),
            image.memory.begin() + static_cast<std::ptrdiff_t>(
                segment.memoryOffset + segment.memorySize));
        if (!addressSpace.map(segment.guestAddress, std::move(bytes),
                              segment.permissions, error)) {
            report.state = "MEMORY_MAP_FAILED";
            report.detail = error;
            return report;
        }
    }
    if (!entryIsExecutable) {
        report.state = "REJECTED";
        report.detail = "Entry point não pertence a um segmento ELF executável.";
        return report;
    }
    if (!addressSpace.mapZeroed(StackBase, StackSize,
                                OrbisGuestMemory::Read | OrbisGuestMemory::Write,
                                error)) {
        report.state = "STACK_MAP_FAILED";
        report.detail = error;
        return report;
    }

    // FEX is preferred only after a real execution bridge exists. At present
    // FexThread::execute returns FEX_NOT_CONNECTED, so use the explicitly
    // limited interpreter rather than claiming FEX execution.
    if (FexManager::isApiAvailable()) {
        const auto fex = FexThread::execute(image.entryPoint,
                                            StackBase + StackSize, budget);
        if (fex.executed) {
            report.instructions = fex.instructions;
            report.finalRip = image.entryPoint;
            report.state = fex.state;
            report.detail = fex.detail;
            return report;
        }
    }

    const auto result = X64Interpreter::run(
        addressSpace, StackBase, StackSize, image.entryPoint, budget);
    report.instructions = result.instructions;
    report.finalRip = result.rip;
    report.state = X64Interpreter::reasonName(result.reason);
    report.detail = result.detail;
    return report;
}

std::string diagnostics() {
    return "Process manager: 1 processo/1 thread; memória convidada e stack de 1 MiB. "
           "FEX bridge preparado, mas ainda sem execução real; interpretador x86-64 "
           "experimental continua limitado a um subconjunto de instruções. "
           "Scheduler, TLS, sinais, syscalls Orbis e threads múltiplas pendentes.";
}

} // namespace OrbisProcessManager
