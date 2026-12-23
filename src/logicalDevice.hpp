#pragma once
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <cstdint>
#include <vector>

#include "vk_mem_alloc.h"

class LogicalDevice {
public:
  LogicalDevice() = default;
  ~LogicalDevice();

  void init(GLFWwindow *window);
  void waitIdle();

  vk::raii::Instance &getInstance() { return instance; }
  vk::raii::PhysicalDevice &getPhysicalDevice() { return physicalDevice; }
  vk::raii::Device &getdevice() { return device; }
  vk::raii::Device &getLogicalDevice() { return device; }
  vk::raii::Queue &GetQueue() { return m_graphicQueue; }
  vk::raii::SurfaceKHR &getSurface() { return surface; }
  uint32_t getQueueIndex() const { return queueIndex; }
  VmaAllocator GetAllocator() const { return m_allocator; }
  VmaAllocator getAllocator() const { return m_allocator; }

private:
  vk::raii::Context context;
  vk::raii::Instance instance{nullptr};
  vk::raii::PhysicalDevice physicalDevice{nullptr};
  vk::raii::Device device{nullptr};
  vk::raii::Queue m_graphicQueue{nullptr};
  vk::raii::SurfaceKHR surface{nullptr};
  uint32_t queueIndex = ~0u;
  VmaAllocator m_allocator = nullptr;
};
