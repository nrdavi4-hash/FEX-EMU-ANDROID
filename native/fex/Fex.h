// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>

namespace FEXCore {
struct HostFeatures;
class SignalDelegator;
class ThunkHandler;
namespace Core { struct CPUState; struct InternalThreadState; }
namespace HLE { class SyscallHandler; }
}

// Owns the real FEXCore Context lifecycle. This is not an ELF loader,
// Linux syscall implementation, or Orbis runtime.
class FexRuntime final {
public:
    FexRuntime(const FEXCore::HostFeatures& hostFeatures,
               FEXCore::SignalDelegator& signalDelegator,
               FEXCore::HLE::SyscallHandler& syscallHandler,
               FEXCore::ThunkHandler& thunkHandler);
    ~FexRuntime();
    FexRuntime(const FexRuntime&) = delete;
    FexRuntime& operator=(const FexRuntime&) = delete;
    FexRuntime(FexRuntime&&) noexcept;
    FexRuntime& operator=(FexRuntime&&) noexcept;

    bool initialize();
    FEXCore::Core::InternalThreadState* createThread(
        const FEXCore::Core::CPUState* initialState = nullptr);
    bool executeThread(FEXCore::Core::InternalThreadState* thread);
    void destroyThread(FEXCore::Core::InternalThreadState* thread);
    bool isInitialized() const noexcept;
    const std::string& lastError() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
