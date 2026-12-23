#pragma once
#include "GraphicPipeline.hpp"
#include "commandPool.hpp"
#include "glfw_guard.h"
#include "imguiUi.hpp"
#include "logicalDevice.hpp"
#include "swapchain.hpp"
#include "texture.hpp"
#include "vertexbuffer.hpp"
#include "video.hpp"

#include <chrono>
#include <cstdint>
#include <memory>
#include <vector>

class Application {
public:
  Application() = default;
  ~Application() = default;

  void run();

private:
  void initWindow();
  void initVulkan();
  void mainLoop();
  void cleanup();
  void drawFrame();
  void createSyncObjects();
  void recreateSwapChain();
  void loadVideo(const std::string &path);

  static void framebufferResizeCallback(GLFWwindow *window, int width,
                                        int height);

  const std::vector<Vertex> m_vertices = {
      {{-1.0f, -1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}},
      {{1.0f, -1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f}},
      {{1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, {1.0f, 0.0f}},
      {{-1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f}}};
  const std::vector<uint16_t> m_indices = {0, 1, 2, 2, 3, 0};

  GlfwGuard m_glfwGuard;
  GLFWwindow *m_window = nullptr;

  LogicalDevice m_logicalDevice;
  SwapChain m_swapchain;
  GraphicPipeline m_graphicPipeline;
  CommandPool m_commandPool;
  VertexBuffer m_vertexBuffer;
  UBObuffer m_uniformBuffer;
  std::unique_ptr<vktexture> m_textureY;
  std::unique_ptr<vktexture> m_textureUV;
  std::unique_ptr<videoply> m_videoPlayer;
  imguiRender m_imguiRender;
  vk::raii::DescriptorPool m_imguiPool{nullptr};

  std::vector<vk::raii::Semaphore> m_presentCompleteSemaphores;
  std::vector<vk::raii::Semaphore> m_renderFinishedSemaphores;
  std::vector<vk::raii::Fence> m_inFlightFences;

  bool m_videoLoaded = false;
  bool m_framebufferResized = false;
  std::chrono::high_resolution_clock::time_point m_lastFrameTime{};
};
