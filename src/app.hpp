#pragma once
#include "GraphicPipeline.hpp"
#include "audio.hpp"
#include "imguiUi.hpp"
#include "logicalDevice.hpp"
#include "physicaldevice.hpp"
#include "swapchain.hpp"
#include "texture.hpp"
#include "utility"
#include "vertexbuffer.hpp"
#include "video.hpp"
#include "vulkan/vulkan.hpp"
#include <GLFW/glfw3.h>

class Application {
public:
  Application();
  void run();

  void initWindow();
  void initVulkan();
  void mainLoop();
  void cleanup();
  void drawFrame();
  void createSyncObjects();
  void recreateSwapChain();

  static void framebufferResizeCallback(GLFWwindow *window, int width,
                                        int height);

private:
  const std::vector<Vertex> vertices = {
      {glm::vec3(-1.0f, -1.0, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f),
       glm::vec2(0.0f, 1.0f)},
      {glm::vec3(1.0f, -1.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f),
       glm::vec2(1.0, 1.0f)},
      {glm::vec3(1.0f, 1.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f),
       glm::vec2(1.0f, 0.0f)},
      {glm::vec3(1.0f, 1.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f),
       glm::vec2(0.0f, 0.0f)}};

  const std::vector<uint16_t> indices = {0, 1, 2, 2, 3, 0};

  GLFWwindow *m_window;
  VulkanInstance m_instance;
  PhysicalDevice m_physicalDevice;
  LogicalDevice m_logicalDevice;
  UBObuffer m_Uniformbuffer;

  Swapchain m_swapchain;
  GraphicPipeline m_graphicPipeline;
  VertexBuffer m_vertexBuffer;
  std::shared_ptr<CommandPool> m_CommandPool;
  std::unique_ptr<texturevk> m_textureY;
  std::unique_ptr<texturevk> m_textureUV;
  std::unique_ptr<videoply> m_videoPlayer;
  imguiRender m_imguiRender;
  vk::raii::DescriptorPool m_imguiPool = nullptr;
  uint32_t &frameIndex = m_CommandPool->GetFrameIndex();
  std::vector<vk::raii::Semaphore> presentCompleteSemaphores;
  std::vector<vk::raii::Semaphore> renderFinishedSemaphores;

  std::vector<vk::raii::Fence> inFlightFences;

  std::chrono::high_resolution_clock::time_point lastFrameTime;
  double frameAccumulator = 0.0;
  bool m_videoLoaded = false;
};
