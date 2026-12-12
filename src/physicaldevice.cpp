#include "physicaldevice.hpp"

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
