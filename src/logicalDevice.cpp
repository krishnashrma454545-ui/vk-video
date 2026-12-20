#include "logicalDevice.hpp"
#include "device.hpp"
#include <vulkan/vulkan.hpp>

LogicalDevice::LogicalDevice() {}

LogicalDevice::~LogicalDevice() {}

void LogicalDevice::init() {}

void LogicalDevice::createLogicalDevice(physicalDevice &physicalDevice,
                                        device &vkdevice) {
  std::vector<vk::QueueFamilyProperties> queueFamilyProperties =
      physicalDevice.getQueueFamilyProperties();

  auto graphicQueueFamilyProperty =
      std::ranges::find_if(queueFamilyProperties, [](auto const &qfp) {
        return (qfp.queueFlags & vk::QueueFlagBits::eGraphics) !=
               static_cast<vk::QueueFlags>(0);
      });

  assert(graphicQueueFamilyProperty != queueFamilyProperties.end() &&
         "No graphic queue family foundd!");

  auto graphicIndex = static_cast<uint32_t>(std::distance(
      queueFamilyProperties.begin(), graphicsQueueFamilyProperty));

  vk::StructureChain<vk::PhysicalDeviceFeatures2,
                     vk::PhysicalDeviceVulkan11Features,
                     vk::PhysicalDeviceVulkan13Features,
                     vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>
      featureChain = {{},
                      {.shaderDrawParameters = true},
                      {.dynamicRendering = true},
                      {.extendedDynamicState = true}};

  float queuePriority = 0.5f;
  vk::DeviceQueueCreateInfo deviceQueueCreateInfo{
      .queueFamilyIndex = graphicIndex,
      .queueCount = 1,
      .pQueuePriorities = &queuePriority};

  vk::DeviceCreateInfo deviceCreateInfo{
      .pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>()
                    .queueCreateInfoCount = 1,
      .pQueueCreateInfos = &deviceQueueCreateInfo,
      .enabledExtensionCount =
          static_cast<uint32_t>(requiredDeviceExtension.size())
              .ppEnabledExtensionNames = requiredDeviceExtension.data(),
  };

  device = vk::raii::Device(physicalDevice, deviceCreateInfo);
  graphicQueue = vk::raii::Queue(device, graphicsIndex, 0);
};

void LogicalDevice::findLogicalDevice(device &vkdevice, GLFWwindow *window) {}
