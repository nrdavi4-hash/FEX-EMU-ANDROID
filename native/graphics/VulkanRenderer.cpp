#include "VulkanRenderer.h"
#include <vulkan/vulkan.h>
namespace VulkanRenderer { std::string diagnostics(){uint32_t n=0;auto r=vkEnumerateInstanceExtensionProperties(nullptr,&n,nullptr);if(r!=VK_SUCCESS)return "Loader Vulkan indisponível.";return "Loader Vulkan acessível; extensões: "+std::to_string(n)+". Dispositivo ainda não enumerado.";}}
