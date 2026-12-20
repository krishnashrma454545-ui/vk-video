#pragma once
#include "device.hpp"
#include "physicaldevice.hpp"
#include <vulkan/vulkan_raii.hpp>

#include "vk_mem_alloc.h"

class LogicalDevice {
public:
  LogicalDevice();
  ~LogicalDevice();
  void init();

  void findLogicalDevice(physicalDevice &physicalDevice, device &vkDevice);
  void createSurface(device &vkDevice, GLFWwindow *window);
  vk::raii::SurfaceKHR &getSurface() { return surface; }
  vk::raii::Device &getdevice() { return device; };
  uint32_t const getQueueIndex() const { return queueIndex; }
  vk::raii::Queue GetQueue() { return m_graphicQueue; }
  VmaAllocator GetAllocator() { return m_allocator; }

private:
  uint32_t queueIndex = ~0;

  vk::raii::Device device{nullptr};
  vk::raii::Queue m_graphicQueue = nullptr;
  vk::raii::SurfaceKHR surface = nullptr;
  VmaAllocator m_allocator = nullptr;

  std::vector<const char *> requireDeviceExtension = {
      vk::KHRSwapchainExtensionName,
      vk::KHRSpirv14ExtensionName,
      vk::KHRSynchronization2ExtensionName,
      vk::KHRCreateRenderpass2ExtensionName,
      vk::KHRDynamicRenderingExtensionName,
  };
};
