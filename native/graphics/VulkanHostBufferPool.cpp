// Copyright (C) 2026 SharpEmu Emulator Project
// Adapted for FEX-EMU-ANDROID (C++ / Vulkan C API).
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Adapted from:
// https://github.com/nrdavi4-hash/sharpemu-arm64/blob/main/src/SharpEmu.Libs/VideoOut/VulkanHostBufferPool.cs

#include "VulkanHostBufferPool.h"

#include <functional>
#include <limits>
#include <stdexcept>
#include <utility>
#include <type_traits>

namespace VulkanHostBufferPool {

Pool::Pool(VkDeviceSize maximumCachedBytes, DestroyCallback destroy)
    : maximumCachedBytes_(maximumCachedBytes), destroy_(std::move(destroy)) {
    if (!destroy_) {
        throw std::invalid_argument("Vulkan buffer pool requires a destroy callback");
    }
}

Pool::~Pool() {
    dispose();
}

std::size_t Pool::KeyHash::operator()(const Key& key) const noexcept {
    const auto usage = static_cast<std::uint64_t>(key.usage);
    const auto capacity = static_cast<std::uint64_t>(key.capacity);
    const auto mixed = capacity ^ (usage + 0x9e3779b97f4a7c15ULL +
                                   (capacity << 6U) + (capacity >> 2U));
    return std::hash<std::uint64_t>{}(mixed);
}

namespace {
template <typename Handle>
std::uint64_t toHandleValue(Handle handle) noexcept {
    if constexpr (std::is_pointer_v<Handle>) {
        return static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(handle));
    } else {
        return static_cast<std::uint64_t>(handle);
    }
}
}

std::uint64_t Pool::handleValue(VkBuffer buffer) noexcept {
    return toHandleValue(buffer);
}

bool Pool::tryRent(const Key& key, Allocation& allocation) {
    std::lock_guard<std::mutex> lock(gate_);
    if (disposed_) return false;

    auto it = available_.find(key);
    if (it == available_.end() || it->second.empty()) {
        allocation = {};
        return false;
    }

    allocation = it->second.back();
    it->second.pop_back();
    cachedHandles_.erase(handleValue(allocation.buffer));
    cachedBytes_ -= allocation.key.capacity;

    if (it->second.empty()) available_.erase(it);
    return true;
}

bool Pool::registerAllocation(const Allocation& allocation) {
    if (allocation.buffer == VK_NULL_HANDLE ||
        allocation.memory == VK_NULL_HANDLE ||
        allocation.key.capacity == 0) {
        return false;
    }

    std::lock_guard<std::mutex> lock(gate_);
    if (disposed_) return false;
    return allocations_.emplace(handleValue(allocation.buffer), allocation).second;
}

bool Pool::returnBuffer(VkBuffer buffer, VkDeviceMemory memory) {
    Allocation toDestroy{};
    bool mustDestroy = false;

    {
        std::lock_guard<std::mutex> lock(gate_);
        if (disposed_) return false;

        const auto handle = handleValue(buffer);
        auto it = allocations_.find(handle);
        if (it == allocations_.end() || it->second.memory != memory) {
            return false;
        }

        if (!cachedHandles_.insert(handle).second) {
            return true;
        }

        const Allocation allocation = it->second;
        if (cachedBytes_ > maximumCachedBytes_ ||
            allocation.key.capacity > maximumCachedBytes_ - cachedBytes_) {
            cachedHandles_.erase(handle);
            allocations_.erase(it);
            toDestroy = allocation;
            mustDestroy = true;
        } else {
            available_[allocation.key].push_back(allocation);
            cachedBytes_ += allocation.key.capacity;
        }
    }

    // Vulkan destruction runs outside the pool mutex to avoid lock-order inversion.
    if (mustDestroy) destroy_(toDestroy);
    return true;
}

void Pool::dispose() {
    std::vector<Allocation> toDestroy;
    {
        std::lock_guard<std::mutex> lock(gate_);
        if (disposed_) return;
        disposed_ = true;

        toDestroy.reserve(allocations_.size());
        for (const auto& entry : allocations_) {
            toDestroy.push_back(entry.second);
        }

        allocations_.clear();
        available_.clear();
        cachedHandles_.clear();
        cachedBytes_ = 0;
    }

    // The caller must ensure GPU work is complete and VkDevice is still valid.
    for (const auto& allocation : toDestroy) {
        destroy_(allocation);
    }
}

VkDeviceSize Pool::maximumCachedBytes() const noexcept {
    return maximumCachedBytes_;
}

VkDeviceSize Pool::cachedBytes() const noexcept {
    std::lock_guard<std::mutex> lock(gate_);
    return cachedBytes_;
}

std::size_t Pool::allocationCount() const noexcept {
    std::lock_guard<std::mutex> lock(gate_);
    return allocations_.size();
}

} // namespace VulkanHostBufferPool
