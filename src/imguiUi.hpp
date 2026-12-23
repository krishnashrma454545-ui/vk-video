#pragma once
#include "logicalDevice.hpp"

#include <imgui.h>
#include <string>
#include <vulkan/vulkan_raii.hpp>

class videoply;

class imguiRender {
public:
  imguiRender() = default;
  ~imguiRender() = default;

  void init(LogicalDevice &logicalDevice, vk::raii::DescriptorPool &imguiPool,
            uint32_t swapchainImageCount, vk::Format swapchainFormat,
            GLFWwindow *window);

  void RenderImgui(const vk::raii::CommandBuffer &commandBuffer, float width,
                   float height, videoply &videoPlayer);

  void cleanupImgui();

  bool hasFileRequest() const { return m_fileRequested; }
  std::string consumeFileRequest() {
    m_fileRequested = false;
    std::string path = m_requestedPath;
    m_requestedPath.clear();
    return path;
  }

private:
  bool m_initialized = false;
  bool m_fileRequested = false;
  std::string m_requestedPath;
};
