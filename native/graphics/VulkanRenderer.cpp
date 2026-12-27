#include "VulkanRenderer.h"

#include <vulkan/vulkan.h>

#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace VulkanRenderer {
namespace {

bool hasExtension(const std::vector<VkExtensionProperties>& extensions,
                  const char* name) {
    return std::any_of(extensions.begin(), extensions.end(),
        [name](const VkExtensionProperties& extension) {
            return std::string(extension.extensionName) == name;
        });
}

bool containsMali(const char* name) {
    return std::string(name).find("Mali") != std::string::npos;
}

} // namespace

std::string diagnostics() {
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "FEX-EMU-ANDROID Mali capability probe";
    app.applicationVersion = VK_MAKE_VERSION(0, 2, 0);
    app.pEngineName = "FEX-EMU-ANDROID";
    app.engineVersion = VK_MAKE_VERSION(0, 2, 0);
    app.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo create{};
    create.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create.pApplicationInfo = &app;

    VkInstance instance = VK_NULL_HANDLE;
    VkResult result = vkCreateInstance(&create, nullptr, &instance);
    if (result != VK_SUCCESS) {
        return "Vulkan: falha ao criar instância (VkResult=" +
               std::to_string(static_cast<int>(result)) + ").";
    }

    uint32_t count = 0;
    result = vkEnumeratePhysicalDevices(instance, &count, nullptr);
    if (result != VK_SUCCESS || count == 0) {
        vkDestroyInstance(instance, nullptr);
        return "Vulkan: loader presente, mas nenhum dispositivo físico foi enumerado.";
    }

    std::vector<VkPhysicalDevice> devices(count);
    result = vkEnumeratePhysicalDevices(instance, &count, devices.data());
    if (result != VK_SUCCESS) {
        vkDestroyInstance(instance, nullptr);
        return "Vulkan: falha ao enumerar dispositivos físicos.";
    }

    std::ostringstream out;
    out << "Vulkan Android: dispositivos=" << count;

    for (uint32_t i = 0; i < count; ++i) {
        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(devices[i], &props);

        uint32_t extensionCount = 0;
        result = vkEnumerateDeviceExtensionProperties(
            devices[i], nullptr, &extensionCount, nullptr);
        if (result != VK_SUCCESS) {
            out << "\nGPU " << i << ": falha ao enumerar extensões.";
            continue;
        }
        std::vector<VkExtensionProperties> extensions(extensionCount);
        result = vkEnumerateDeviceExtensionProperties(
            devices[i], nullptr, &extensionCount, extensions.data());
        if (result != VK_SUCCESS) {
            out << "\nGPU " << i << ": falha ao ler extensões.";
            continue;
        }

        VkPhysicalDeviceMemoryProperties memory{};
        vkGetPhysicalDeviceMemoryProperties(devices[i], &memory);
        uint64_t deviceLocalBytes = 0;
        for (uint32_t heap = 0; heap < memory.memoryHeapCount; ++heap) {
            if ((memory.memoryHeaps[heap].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0) {
                deviceLocalBytes += memory.memoryHeaps[heap].size;
            }
        }

        uint32_t queueCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &queueCount, nullptr);
        std::vector<VkQueueFamilyProperties> queues(queueCount);
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &queueCount, queues.data());
        bool graphics = false;
        bool compute = false;
        for (const auto& queue : queues) {
            graphics = graphics || (queue.queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0;
            compute = compute || (queue.queueFlags & VK_QUEUE_COMPUTE_BIT) != 0;
        }

        const bool mali = containsMali(props.deviceName) || props.vendorID == 0x13B5;
        const bool swapchain = hasExtension(extensions, VK_KHR_SWAPCHAIN_EXTENSION_NAME);
        const bool timeline = hasExtension(extensions, VK_KHR_TIMELINE_SEMAPHORE_EXTENSION_NAME);
        const bool descriptorIndexing =
            hasExtension(extensions, VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME);
        const bool dynamicRendering =
            hasExtension(extensions, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME);

        out << "\nGPU " << i << ": " << props.deviceName
            << "\n  vendor=0x" << std::hex << props.vendorID
            << " device=0x" << props.deviceID << std::dec
            << "\n  API=" << VK_VERSION_MAJOR(props.apiVersion) << "."
            << VK_VERSION_MINOR(props.apiVersion) << "."
            << VK_VERSION_PATCH(props.apiVersion)
            << " driverVersion=" << props.driverVersion
            << "\n  mali_candidate=" << (mali ? "yes" : "no")
            << " graphics=" << (graphics ? "yes" : "no")
            << " compute=" << (compute ? "yes" : "no")
            << "\n  deviceLocalBytes=" << deviceLocalBytes
            << "\n  swapchain=" << (swapchain ? "yes" : "no")
            << " timelineSemaphore=" << (timeline ? "yes" : "no")
            << " descriptorIndexing=" << (descriptorIndexing ? "yes" : "no")
            << " dynamicRendering=" << (dynamicRendering ? "yes" : "no")
            << "\n  present=not_tested (no Android surface created)";
    }

    vkDestroyInstance(instance, nullptr);
    out << "\nResultado: capability probe apenas. Isto NÃO cria uma ponte Vortek, "
           "não traduz shaders GCN/PS4 e não comprova que um jogo renderiza na Mali.";
    return out.str();
}

} // namespace VulkanRenderer
