// SPDX-License-Identifier: MIT
#include "FexPlatform.h"

#include "Fex.h"

#include <FEXCore/Config/Config.h>
#include <FEXCore/Core/CodeCache.h>
#include <FEXCore/Core/CoreState.h>
#include <FEXCore/Core/HostFeatures.h>
#include <FEXCore/Core/SignalDelegator.h>
#include <FEXCore/Core/Thunks.h>
#include <FEXCore/Core/X86Enums.h>
#include <FEXCore/HLE/SyscallHandler.h>

#include <cerrno>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unistd.h>

namespace FexPlatform {
namespace {

class AndroidSignalDelegator final : public FEXCore::SignalDelegator {
};

class AndroidThunkHandler final : public FEXCore::ThunkHandler {
public:
    FEXCore::ThunkedFunction* LookupThunk(
        const FEXCore::IR::SHA256Sum&) override {
        // No guest-to-host thunks are registered in this milestone.
        return nullptr;
    }
};

class AndroidSyscallHandler final : public FEXCore::HLE::SyscallHandler {
public:
    void HandleSyscall(FEXCore::Core::CpuStateFrame* frame) override {
        // Deliberately fail closed. Only the Linux x86-64 syscall ABI return
        // is provided; no guest syscall is forwarded to Android.
        if (frame == nullptr) {
            return;
        }

        frame->State.gregs[FEXCore::X86State::REG_RAX] =
            static_cast<std::uint64_t>(-ENOSYS);
        frame->State.rip += 2; // Length of the x86-64 SYSCALL instruction.
    }

    FEXCore::HLE::ExecutableRangeInfo QueryGuestExecutableRange(
        FEXCore::Core::InternalThreadState*, std::uint64_t) override {
        // No executable guest mappings are registered with FEXCore yet.
        return {0, 0, false};
    }

    std::optional<FEXCore::ExecutableFileSectionInfo>
    LookupExecutableFileSection(
        FEXCore::Core::InternalThreadState*, std::uint64_t) override {
        return std::nullopt;
    }
};

struct PlatformState {
    FEXCore::HostFeatures hostFeatures {};
    AndroidSignalDelegator signalDelegator;
    AndroidSyscallHandler syscallHandler;
    AndroidThunkHandler thunkHandler;
    std::unique_ptr<FexRuntime> runtime;
    std::string error;
    std::mutex mutex;
};

PlatformState& state() {
    static PlatformState instance;
    return instance;
}

FEXCore::HostFeatures makeConservativeHostFeatures() {
    FEXCore::HostFeatures features {};

    // Android arm64 guarantees the AArch64 baseline. Optional host features
    // remain disabled until a verified Android feature detector is integrated.
    features.DCacheLineLog2 = 6; // Conservative 64-byte cache-line assumption.
    features.ProcessFeatures.HostType =
        FEXCore::HostFeatures::HostTypeEnum::Linux;
    features.ProcessFeatures.Is64BitMode = 1;
    features.ProcessPID = static_cast<std::uint32_t>(getpid());

    return features;
}

} // namespace

bool initializeContext() {
    auto& platform = state();
    std::lock_guard<std::mutex> lock(platform.mutex);

    if (platform.runtime && platform.runtime->isInitialized()) {
        return true;
    }

    platform.hostFeatures = makeConservativeHostFeatures();

    // FEXCore must be configured for a 64-bit guest before context creation.
    FEXCore::Config::ReloadMetaLayer();
    FEXCore::Config::Set(FEXCore::Config::CONFIG_IS64BIT_MODE, "1");

    platform.runtime = std::make_unique<FexRuntime>(
        platform.hostFeatures,
        platform.signalDelegator,
        platform.syscallHandler,
        platform.thunkHandler);

    if (!platform.runtime->initialize()) {
        platform.error = platform.runtime->lastError();
        platform.runtime.reset();
        return false;
    }

    platform.error.clear();
    return true;
}

bool isContextInitialized() noexcept {
    auto& platform = state();
    std::lock_guard<std::mutex> lock(platform.mutex);
    return platform.runtime && platform.runtime->isInitialized();
}

std::string diagnostics() {
    auto& platform = state();
    std::lock_guard<std::mutex> lock(platform.mutex);

    if (platform.runtime && platform.runtime->isInitialized()) {
        return "FEXCore context: INITIALIZED. Guest execution remains disabled: "
               "guest mappings, signal routing, Linux syscall emulation, thunks "
               "and thread entry-state setup are not integrated.";
    }

    if (!platform.error.empty()) {
        return "FEXCore context: INITIALIZATION_FAILED: " + platform.error;
    }

    return "FEXCore context: NOT_INITIALIZED.";
}

} // namespace FexPlatform
