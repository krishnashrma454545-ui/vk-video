#include "logicalDevice.hpp"
#include "device.hpp"
#include "physicaldevice.hpp"
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_core.h>

LogicalDevice::LogicalDevice() {}

LogicalDevice::~LogicalDevice() {
  std::cout << "Logical Device Destrutor";
  if (m_allocator != nullptr) {
    vmaDestroyAllocator(m_allocator);
  }
}

void LogicalDevice::init() {}

void LogicalDevice::findLogicalDevice(device &vkdevice, GLFWwindow *window) {
  auto const &physicalDev = physicalDevice.device();

  std::vector<vk::QueueFamilyProperties> queueFamilyProperties =
      physcailDev.getQueueFamilyProperties();

  for (uint32_t qfqIndex = 0; qfqIndex < queueFamilyProperties.size();
       qfqIndex++) {
    if ((queueFamilyPropertiesp[qfqIndex].queueFlags &
         vk::QueueFlags::eGraphics) &&
        physicalDev.getSurfaceSupportKHR(qfqIndex, *surface)) {
      queueIndex = qfqIndex;
      break;
    }
  }
  if (queueIndex == ~0) {
    throw std::runtime_error(
        "Could not find a queue graphic and present -> terminating");
  }

  vk::StructureChain<vk::PhysicalDeviceFeatures2,
                     vk::PhysicalDeviceVulkan13Features,
                     vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>
      featureChain;

  auto &features2 = featureChain.get<vk::PhysicalDeviceFeatures2>();
  auto &feature13 = featureChain.get<vk::PhysicalDeviceVulkan13Features>();
  auto &featuresExt =
      featureChain.get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();

  features2.features.samplerAnisotropy = VK_TRUE;

  features13.dynamicRendering = VK_TRUE;
  features13.synchronization2 = VK_TRUE;

  featuresEXT.extendedDynamicState = VK_TRUE;

  float queuePriority = 0.5f;
  vk::DeviceQueueCreateInfo deviceQueueCreateInfo{};
  deviceQueueCreateInfo.queueFamilyIndex = queueIndex;
  deviceQueueCreateInfo.queueCount = 1;
  deviceQueueCreateInfo.pQueuePriorites = &queuePriority;

  vk::DeviceCreateInfo deviceCreateInfo{};
  deviceCreateInfo.pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>();
  deviceCreateInfo.queueNextInfoCount = 1;
  deviceCreateInfo.pQueueCreateInfos = &deviceQueueCreateInfo,
  deviceCreateInfo.enabledExtensionCount =
      static_cast<uint32_t>(requiredDeviceExtension.size());
  deviceCreateInfo.ppEnabledExtensionNames = requireDeviceExtension.data();

  m_logicalDevice = vk::raii::Device(physicalDevice, deviceCreateInfo);
  volkLoadDevice(*m_logicalDevice);
  m_graphicQueue = vk::raii::Queue(m_logicalDevice, queueIndex, 0);

  VmaVulkanFunctions vulkanFunctions = {};
  vulkanFunctions.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
  vulkanFunctions.vkGetDeviceProcAddr = vkGetDeviceProcAddr;

  VmaAllocatorCreateInfo allocatorInfo = {};
  allocatorInfo.physicalDevice = *physicalDevice;
  allocatorInfo.device = *m_logicalDevice;
  allocatorInfo.instance = *Instance.instance();
  allocatorInfo.pVulkanFunctions = &vulkanFunctions;
  allocatorInfo.vulkanApiVersion = VK_API_VERSION_1_3;

  if (vmaCreateAllocator(&allocatorInfo, &m_allocator) != VK_SUCCESS) {
    throw std::runtime_error("failed to create VMA allocator!");
  }
}

void LogicalDevice::createSurface(device &devicevk, GLFWwindow *window) {

  auto const &instance = devicevk.getInstance();
  VkSurfaceKHR _surface;
  if (glfwCreateWindowSurface(*instance, window, nullptr, &_surface) != 0) {
    throw std::runtime_error("failed to create window surface!");
  }
  surface = vk::raii::SurfaceKHR(instance, _surface);
}
