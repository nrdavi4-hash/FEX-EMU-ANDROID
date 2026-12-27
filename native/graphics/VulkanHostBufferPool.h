// Copyright (C) 2026 SharpEmu Emulator Project
// Adapted for FEX-EMU-ANDROID (C++ / Vulkan C API).
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Adapted from:
// https://github.com/nrdavi4-hash/sharpemu-arm64/blob/main/src/SharpEmu.Libs/VideoOut/VulkanHostBufferPool.cs

#pragma once

#include <vulkan/vulkan.h>
#include <cstdint>
#include <functional>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace VulkanHostBufferPool {

struct Key {
    VkBufferUsageFlags usage = 0;
    VkDeviceSize capacity = 0;

    bool operator==(const Key& other) const noexcept {
        return usage == other.usage && capacity == other.capacity;
    }
};

struct Allocation {
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    Key key{};
    void* mapped = nullptr;
};

using DestroyCallback = std::function<void(const Allocation&)>;

class Pool final {
public:
    explicit Pool(VkDeviceSize maximumCachedBytes, DestroyCallback destroy);
    ~Pool();

    Pool(const Pool&) = delete;
    Pool& operator=(const Pool&) = delete;

    bool tryRent(const Key& key, Allocation& allocation);
    bool registerAllocation(const Allocation& allocation);
    bool returnBuffer(VkBuffer buffer, VkDeviceMemory memory);

    // Call only after the device is idle and before destroying VkDevice.
    void dispose();

    VkDeviceSize maximumCachedBytes() const noexcept;
    VkDeviceSize cachedBytes() const noexcept;
    std::size_t allocationCount() const noexcept;

private:
    struct KeyHash {
        std::size_t operator()(const Key& key) const noexcept;
    };

    static std::uint64_t handleValue(VkBuffer buffer) noexcept;

    mutable std::mutex gate_;
    std::unordered_map<Key, std::vector<Allocation>, KeyHash> available_;
    std::unordered_map<std::uint64_t, Allocation> allocations_;
    std::unordered_set<std::uint64_t> cachedHandles_;
    VkDeviceSize maximumCachedBytes_ = 0;
    VkDeviceSize cachedBytes_ = 0;
    DestroyCallback destroy_;
    bool disposed_ = false;
};

} // namespace VulkanHostBufferPool
