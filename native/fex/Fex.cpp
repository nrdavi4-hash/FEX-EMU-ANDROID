// SPDX-License-Identifier: MIT
#include <atomic>

#include "Fex.h"

#include <FEXCore/Core/Context.h>
#include <FEXCore/Core/CoreState.h>
#include <FEXCore/Core/HostFeatures.h>
#include <FEXCore/Core/SignalDelegator.h>
#include <FEXCore/Debug/InternalThreadState.h>
#include <FEXCore/HLE/SyscallHandler.h>

#include <algorithm>
#include <utility>
#include <vector>

struct FexRuntime::Impl {
    const FEXCore::HostFeatures& hostFeatures;
    FEXCore::SignalDelegator& signalDelegator;
    FEXCore::HLE::SyscallHandler& syscallHandler;
    FEXCore::ThunkHandler& thunkHandler;
    fextl::unique_ptr<FEXCore::Context::Context> context;
    std::vector<FEXCore::Core::InternalThreadState*> threads;
    std::string error;

    Impl(const FEXCore::HostFeatures& features,
         FEXCore::SignalDelegator& signals,
         FEXCore::HLE::SyscallHandler& syscalls,
         FEXCore::ThunkHandler& thunks)
        : hostFeatures(features), signalDelegator(signals),
          syscallHandler(syscalls), thunkHandler(thunks) {}

    ~Impl() {
        if (context) {
            for (auto* thread : threads) {
                if (thread) context->DestroyThread(thread);
            }
        }
    }
};

FexRuntime::FexRuntime(const FEXCore::HostFeatures& hostFeatures,
                       FEXCore::SignalDelegator& signalDelegator,
                       FEXCore::HLE::SyscallHandler& syscallHandler,
                       FEXCore::ThunkHandler& thunkHandler)
    : impl_(std::make_unique<Impl>(hostFeatures, signalDelegator,
                                  syscallHandler, thunkHandler)) {}

FexRuntime::~FexRuntime() = default;
FexRuntime::FexRuntime(FexRuntime&&) noexcept = default;
FexRuntime& FexRuntime::operator=(FexRuntime&&) noexcept = default;

bool FexRuntime::initialize() {
    if (!impl_) return false;
    if (impl_->context) return true;
    impl_->context = FEXCore::Context::Context::CreateNewContext(impl_->hostFeatures);
    if (!impl_->context) {
        impl_->error = "CreateNewContext retornou contexto nulo.";
        return false;
    }
    impl_->context->SetSignalDelegator(&impl_->signalDelegator);
    impl_->context->SetSyscallHandler(&impl_->syscallHandler);
    impl_->context->SetThunkHandler(&impl_->thunkHandler);
    if (!impl_->context->InitCore()) {
        impl_->error = "FEXCore::Context::InitCore falhou.";
        impl_->context.reset();
        return false;
    }
    impl_->error.clear();
    return true;
}

FEXCore::Core::InternalThreadState* FexRuntime::createThread(
    const FEXCore::Core::CPUState* initialState) {
    if (!impl_ || !impl_->context) {
        if (impl_) impl_->error = "Inicialize o FEXCore antes de criar threads.";
        return nullptr;
    }
    auto* thread = impl_->context->CreateThread(initialState);
    if (!thread) {
        impl_->error = "CreateThread retornou nulo.";
        return nullptr;
    }
    impl_->threads.push_back(thread);
    impl_->error.clear();
    return thread;
}

bool FexRuntime::executeThread(FEXCore::Core::InternalThreadState* thread) {
    if (!impl_ || !impl_->context || !thread) {
        if (impl_) impl_->error = "Contexto ou thread FEX inválido.";
        return false;
    }
    const auto found = std::find(impl_->threads.begin(), impl_->threads.end(), thread);
    if (found == impl_->threads.end()) {
        impl_->error = "A thread não pertence a este FexRuntime.";
        return false;
    }
    impl_->context->ExecuteThread(thread);
    impl_->error.clear();
    return true;
}

void FexRuntime::destroyThread(FEXCore::Core::InternalThreadState* thread) {
    if (!impl_ || !impl_->context || !thread) return;
    const auto found = std::find(impl_->threads.begin(), impl_->threads.end(), thread);
    if (found == impl_->threads.end()) return;
    impl_->context->DestroyThread(thread);
    impl_->threads.erase(found);
}

bool FexRuntime::isInitialized() const noexcept {
    return impl_ && static_cast<bool>(impl_->context);
}

const std::string& FexRuntime::lastError() const noexcept {
    static const std::string movedFromError = "FexRuntime movido.";
    return impl_ ? impl_->error : movedFromError;
}
