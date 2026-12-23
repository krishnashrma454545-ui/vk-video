#include "app.hpp"

#include <array>
#include <chrono>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
constexpr uint32_t kWidth = 1280;
constexpr uint32_t kHeight = 720;

std::vector<const char *> validationLayers = {
    "VK_LAYER_KHRONOS_validation"};
} // namespace

void Application::run() {
  initWindow();
  initVulkan();
  mainLoop();
  cleanup();
}

void Application::initWindow() {
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

  m_window = glfwCreateWindow(kWidth, kHeight, "Vulkan Video Player", nullptr,
                              nullptr);
  if (m_window == nullptr) {
    throw std::runtime_error("Application: failed to create GLFW window");
  }

  glfwSetWindowUserPointer(m_window, this);
  glfwSetFramebufferSizeCallback(m_window,
                                 &Application::framebufferResizeCallback);
}

void Application::initVulkan() {
  m_logicalDevice.init(m_window);
  m_swapchain.init(m_logicalDevice, m_window);

  m_commandPool.Init(m_logicalDevice);
  m_commandPool.createCommandBuffer(m_logicalDevice);

  m_textureY = std::make_unique<vktexture>();
  m_textureY->CreateTextureForVideo(m_logicalDevice, m_commandPool, 1, 1,
                                    vk::Format::eR8Unorm);
  const uint8_t blackY[1] = {0};
  m_textureY->updateTexture(blackY, 1, 1, m_logicalDevice, m_commandPool);

  m_textureUV = std::make_unique<vktexture>();
  m_textureUV->CreateTextureForVideo(m_logicalDevice, m_commandPool, 1, 1,
                                     vk::Format::eR8G8Unorm);
  const uint8_t blackUV[2] = {128, 128};
  m_textureUV->updateTexture(blackUV, 1, 1, m_logicalDevice, m_commandPool);

  m_uniformBuffer.createDescriptorSetLayout(m_logicalDevice);
  const uint32_t frameCount = m_commandPool.GetMaxFramesInFlight();
  m_uniformBuffer.createUniformBuffers(m_logicalDevice, frameCount);
  m_uniformBuffer.createDescriptorPool(m_logicalDevice, frameCount);
  m_uniformBuffer.createDescriptorSets(
      m_logicalDevice, *m_textureY->getImageView(), *m_textureY->getSampler(),
      *m_textureUV->getImageView(), *m_textureUV->getSampler(), frameCount);

  m_graphicPipeline.init(m_logicalDevice, m_swapchain,
                         *m_uniformBuffer.getDescriptorSetLayout());
  m_vertexBuffer.init(m_logicalDevice, m_commandPool, m_vertices, m_indices);

  m_videoPlayer = std::make_unique<videoply>();

  m_imguiRender.init(m_logicalDevice, m_imguiPool, m_swapchain.getImageCount(),
                     m_swapchain.getSurfaceFormat().format, m_window);
  createSyncObjects();
}

void Application::createSyncObjects() {
  auto &device = m_logicalDevice.getdevice();
  const uint32_t frameCount = m_commandPool.GetMaxFramesInFlight();

  m_presentCompleteSemaphores.clear();
  m_inFlightFences.clear();
  m_renderFinishedSemaphores.clear();

  for (uint32_t i = 0; i < frameCount; ++i) {
    m_presentCompleteSemaphores.emplace_back(device, vk::SemaphoreCreateInfo{});
    vk::FenceCreateInfo fenceInfo{};
    fenceInfo.flags = vk::FenceCreateFlagBits::eSignaled;
    m_inFlightFences.emplace_back(device, fenceInfo);
  }

  for (uint32_t i = 0; i < m_swapchain.getImageCount(); ++i) {
    m_renderFinishedSemaphores.emplace_back(device,
                                            vk::SemaphoreCreateInfo{});
  }
}

void Application::mainLoop() {
  while (!glfwWindowShouldClose(m_window)) {
    glfwPollEvents();
    drawFrame();
  }
  m_logicalDevice.waitIdle();
}

void Application::cleanup() {
  if (m_logicalDevice.GetAllocator() != nullptr) {
    m_logicalDevice.waitIdle();
  }
  m_imguiRender.cleanupImgui();
  m_videoPlayer.reset();
}

void Application::recreateSwapChain() {
  int width = 0;
  int height = 0;
  glfwGetFramebufferSize(m_window, &width, &height);
  while ((width == 0 || height == 0) && !glfwWindowShouldClose(m_window)) {
    glfwGetFramebufferSize(m_window, &width, &height);
    glfwWaitEvents();
  }
  if (glfwWindowShouldClose(m_window)) {
    return;
  }

  m_logicalDevice.waitIdle();
  m_swapchain.recreate(m_logicalDevice, m_window);
  createSyncObjects();
}

void Application::loadVideo(const std::string &path) {
  if (!m_videoPlayer->open(path)) {
    return;
  }
  m_logicalDevice.waitIdle();
  m_videoPlayer->decodeNextFrame();

  const uint32_t width = static_cast<uint32_t>(m_videoPlayer->getWidth());
  const uint32_t height = static_cast<uint32_t>(m_videoPlayer->getHeight());
  if (width == 0 || height == 0) {
    return;
  }

  m_textureY = std::make_unique<vktexture>();
  m_textureY->CreateTextureForVideo(m_logicalDevice, m_commandPool, width,
                                    height, vk::Format::eR8Unorm);
  m_textureY->updateTexture(m_videoPlayer->getYPlane(), width, height,
                            m_logicalDevice, m_commandPool);

  m_textureUV = std::make_unique<vktexture>();
  m_textureUV->CreateTextureForVideo(m_logicalDevice, m_commandPool, width / 2,
                                     height / 2, vk::Format::eR8G8Unorm);
  m_textureUV->updateTexture(m_videoPlayer->getUVPlane(), width / 2, height / 2,
                             m_logicalDevice, m_commandPool);

  const uint32_t frameCount = m_commandPool.GetMaxFramesInFlight();
  m_uniformBuffer.resetDescriptorPool(m_logicalDevice, frameCount);
  m_uniformBuffer.createDescriptorSets(
      m_logicalDevice, *m_textureY->getImageView(), *m_textureY->getSampler(),
      *m_textureUV->getImageView(), *m_textureUV->getSampler(), frameCount);

  m_videoLoaded = true;
  m_lastFrameTime = std::chrono::high_resolution_clock::now();
}

void Application::drawFrame() {
  auto &device = m_logicalDevice.getdevice();
  auto &queue = m_logicalDevice.GetQueue();
  uint32_t &frameIndex = m_commandPool.GetFrameIndex();
  const uint32_t maxFramesInFlight = m_commandPool.GetMaxFramesInFlight();
  const uint32_t frame = frameIndex;

  const vk::Result waitResult =
      device.waitForFences(*m_inFlightFences[frame], VK_TRUE, UINT64_MAX);
  if (waitResult != vk::Result::eSuccess) {
    throw std::runtime_error("Application: failed to wait for frame fence");
  }

  auto [acquireResult, imageIndex] =
      m_swapchain.getSwapChain().acquireNextImage(
          UINT64_MAX, *m_presentCompleteSemaphores[frame], nullptr);
  if (acquireResult == vk::Result::eErrorOutOfDateKHR) {
    recreateSwapChain();
    return;
  }
  if (acquireResult != vk::Result::eSuccess &&
      acquireResult != vk::Result::eSuboptimalKHR) {
    throw std::runtime_error(
        "Application: failed to acquire swap chain image");
  }

  device.resetFences(*m_inFlightFences[frame]);

  if (m_imguiRender.hasFileRequest()) {
    loadVideo(m_imguiRender.consumeFileRequest());
  }

  if (m_videoLoaded && m_videoPlayer->isPlaying()) {
    const auto now = std::chrono::high_resolution_clock::now();
    const double elapsed =
        std::chrono::duration<double>(now - m_lastFrameTime).count();
    if (elapsed >= m_videoPlayer->getFrameDuration()) {
      if (m_videoPlayer->decodeNextFrame()) {
        const uint32_t width =
            static_cast<uint32_t>(m_videoPlayer->getWidth());
        const uint32_t height =
            static_cast<uint32_t>(m_videoPlayer->getHeight());
        m_textureY->updateTexture(m_videoPlayer->getYPlane(), width, height,
                                  m_logicalDevice, m_commandPool);
        m_textureUV->updateTexture(m_videoPlayer->getUVPlane(), width / 2,
                                   height / 2, m_logicalDevice, m_commandPool);
      }
      m_lastFrameTime = now;
    }
  }

  const auto extent = m_swapchain.getExtent();
  const float videoWidth =
      m_videoLoaded ? static_cast<float>(m_videoPlayer->getWidth()) : 1.0f;
  const float videoHeight =
      m_videoLoaded ? static_cast<float>(m_videoPlayer->getHeight()) : 1.0f;
  m_uniformBuffer.updateUniformBuffer(
      frame, static_cast<float>(extent.width),
      static_cast<float>(extent.height), videoWidth, videoHeight);

  m_commandPool.recordCommandbuffer(m_vertexBuffer, m_graphicPipeline,
                                    imageIndex, m_swapchain, m_uniformBuffer,
                                    &m_imguiRender, m_videoPlayer.get());

  vk::PipelineStageFlags waitStage =
      vk::PipelineStageFlagBits::eColorAttachmentOutput;
  vk::SubmitInfo submitInfo{};
  submitInfo.waitSemaphoreCount = 1;
  submitInfo.pWaitSemaphores = &*m_presentCompleteSemaphores[frame];
  submitInfo.pWaitDstStageMask = &waitStage;
  submitInfo.commandBufferCount = 1;
  vk::CommandBuffer cmd = *m_commandPool.GetCommandBuffer();
  submitInfo.pCommandBuffers = &cmd;
  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores = &*m_renderFinishedSemaphores[imageIndex];

  queue.submit(submitInfo, *m_inFlightFences[frame]);

  vk::PresentInfoKHR presentInfo{};
  presentInfo.waitSemaphoreCount = 1;
  presentInfo.pWaitSemaphores = &*m_renderFinishedSemaphores[imageIndex];
  presentInfo.swapchainCount = 1;
  vk::SwapchainKHR swapchainHandle = *m_swapchain.getSwapChain();
  presentInfo.pSwapchains = &swapchainHandle;
  presentInfo.pImageIndices = &imageIndex;

  const vk::Result presentResult = queue.presentKHR(presentInfo);
  if (presentResult == vk::Result::eSuboptimalKHR ||
      presentResult == vk::Result::eErrorOutOfDateKHR || m_framebufferResized) {
    m_framebufferResized = false;
    recreateSwapChain();
  } else if (presentResult != vk::Result::eSuccess) {
    throw std::runtime_error("Application: failed to present swap chain image");
  }

  frameIndex = (frame + 1) % maxFramesInFlight;
}

void Application::framebufferResizeCallback(GLFWwindow *window, int width,
                                            int height) {
  (void)width;
  (void)height;
  auto *app = static_cast<Application *>(glfwGetWindowUserPointer(window));
  if (app != nullptr) {
    app->m_framebufferResized = true;
  }
}

int main() {
  try {
    Application app;
    app.run();
  } catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
