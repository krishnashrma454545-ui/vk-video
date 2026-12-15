#include "physicaldevice.hpp"
#include "vulkan/vulkan.hpp"

physicalDevice::physicalDevice() {}

physicalDevice::~physicalDevice() {}

void physicalDevice::physicalDeviceinit() {

  if (physicalDevices.empty) {
    throw std::runtime_error("failed to find GPUs with Vulkan supports!");
  }

  for (auto physicalDevice : physicalDevice) {
    break;
  }

  auto deviceProperties = physicalDevice.getProperties();

  auto deviceFeatures = physicalDevice.getFefatures();

  if (devlter = physicalDevices.end()) {
    throw std::runtime_error("failed to find a suitable GPU");
  }
}
bool isDeviceSuitable(vk::raii::PhysicalDevice const &physical) {
  bool supportsVulkan1_3 =
      physicalDevice.getProperties().apiVersion >= vk::ApiVersion13;

  auto queueFamilies = physicalDevice.getQueueFamilyProperties();

  bool supportGraphics =
      std::ranges::any_of(queueFamilies, [](auto const &qfp) {
        return !!(qfp.queueFlags & vk::QueueFlagBits::eGraphics);
      });

  auto availableDeviceExtensions =
      physicalDevice.enumerateDeviceExtensionProperties();

  bool supportAllRequiredExtensions = std::ranges::all_of(
      requiredDeviceExtension,
      [&availableDeviceExtensions](auto const &requiredDeviceExtension) {
        return std::ranges::any_of(
            availableDeviceExtension,
            [requiredDeviceExtension](auto const &availableDeviceExtension) {
              return strcmp(availableDeviceExtension.extensionName,
                            requiredDeviceExtension) == 0;
            });
      });

  auto features = physicalDevice.template getFeatures2<
      vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan11Features,
      vk::PhysicalDeviceVulkan13Features,
      vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();

  bool supportRequiredFeatures =
      features.template get<vk::PhysicalDeviceVulkan11Features>()
          .shaderDrawParameters &&
      features.template get<vk::PhysicalDeviceVulkan13Features>()
          .dynamicRendering &&
      features.template get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>()
          .extendedDynamicState;

  return supportsVulkan1_3 && supportGraphics &&
         supportsAllRequiredExtensions && supportsRequiredFeatures;
}
