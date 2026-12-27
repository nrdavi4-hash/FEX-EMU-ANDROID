#include "VulkanRenderer.h"

#include <vulkan/vulkan.h>
#include <sstream>
#include <vector>

namespace VulkanRenderer {

std::string diagnostics() {
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "FEX-EMU-ANDROID diagnostics";
    app.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    app.pEngineName = "FEX-EMU-ANDROID";
    app.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    app.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo create{};
    create.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create.pApplicationInfo = &app;

    VkInstance instance = VK_NULL_HANDLE;
    VkResult result = vkCreateInstance(&create, nullptr, &instance);
    if (result != VK_SUCCESS) {
        return "Falha ao criar instância Vulkan (VkResult=" +
               std::to_string(static_cast<int>(result)) + ").";
    }

    uint32_t count = 0;
    result = vkEnumeratePhysicalDevices(instance, &count, nullptr);
    if (result != VK_SUCCESS || count == 0) {
        vkDestroyInstance(instance, nullptr);
        return "Loader Vulkan presente, mas nenhum dispositivo físico foi enumerado.";
    }

    std::vector<VkPhysicalDevice> devices(count);
    result = vkEnumeratePhysicalDevices(instance, &count, devices.data());
    if (result != VK_SUCCESS) {
        vkDestroyInstance(instance, nullptr);
        return "Falha ao enumerar dispositivos Vulkan.";
    }

    std::ostringstream out;
    out << "Vulkan: instância criada; dispositivos: " << count;
    for (uint32_t i = 0; i < count; ++i) {
        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(devices[i], &props);
        out << "\nGPU " << i << ": " << props.deviceName
            << " | API " << VK_VERSION_MAJOR(props.apiVersion) << "."
            << VK_VERSION_MINOR(props.apiVersion) << "."
            << VK_VERSION_PATCH(props.apiVersion)
            << " | vendor=0x" << std::hex << props.vendorID
            << " device=0x" << props.deviceID << std::dec;

        uint32_t queueCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &queueCount, nullptr);
        std::vector<VkQueueFamilyProperties> queues(queueCount);
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &queueCount, queues.data());
        bool graphics = false;
        bool compute = false;
        for (const auto& q : queues) {
            graphics = graphics || (q.queueFlags & VK_QUEUE_GRAPHICS_BIT);
            compute = compute || (q.queueFlags & VK_QUEUE_COMPUTE_BIT);
        }
        out << " | graphics=" << (graphics ? "yes" : "no")
            << " compute=" << (compute ? "yes" : "no");
    }

    vkDestroyInstance(instance, nullptr);
    out << "\nNota: diagnóstico do Vulkan Android; não é uma ponte Vulkan para o rootfs Linux.";
    return out.str();
}

}
