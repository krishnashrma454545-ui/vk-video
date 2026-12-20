#include "app.hpp"
#include "glm/glm.hpp"
#include "imgui.h"
#include "imguiUi.hpp"
#include <sys/poll.h>

constexpr uint32_t width = 1920;
constexpr uint32_t height = 1080;

void Application::run() {
  initWindow();
  initVulkan();
  mainLoop();
  cleanup();
}

Application::Application()
    : m_window(nullptr), presentCompleteSemaphores(),
      renderFinishedSemaphores(), inFlightFences(),
      m_CommandPool(std::make_shared<CommandPool>()) {}

void Application::initVulkan() {
  std::cout << "Vulkan initalized ";
  m_instance.createInstance();
  m_logicalDevice.createPhysicalDevice(m_physicalDevice);
  m_physicalDevice.createPhysicaldevice(m_physicalDevice, m_instance);
  m_logicalDevice.findLogicaldevice(m_physicalDevice, instance);
  m_swapchain.createImageViews(m_logicalDevice);
  m_UniformBuffer.createDescriptorSetLayout(
      m_logicalDevice, m_commandPool->GetMaxFramesInFlight());
    m_graphicPipeline.Init(m_logicalDevice,m_swapchain,GetExtent()),
      m_UniformBuffer,m_swapChain.getSurfaceFormat());

    m_CommandPool->Init(m_logicalDevice);

    m_videoPlayer = std::make_unique<videoply>();

    m_textureY = std::make_unique<texturevk>();
    m_textureY->setAllocator(m_logicalDevice.GetAllocator());
    m_textureY->CreateTextureForVideo(m_Uniformbuffer, m_logicalDevice,
                                      *m_CommandPool, 1, 1,
                                      vk::Format::eR8Unorm);
    {
      uint8_t blackY[1] = {0};
      m_textureY->updateTexture(blackY, 1, 1, m_logicalDevice, *m_CommandPool);
    }

    m_textureUV = std::make_unique<texturevk>();
    m_textureUV->setAllocator(m_logicalDevice.GetAllocator());
    m_tectureUV->CreateTextureForVideo(m_Uniformbuffer, m_logicalDevice,
                                       *m_CommandPool, 1, 1,
                                       vk::Format::eR8G8Unorm);

    {
      uint8_t blackUV[2] = {128, 128};
      m_textureUV->updateTexture(blackUV, 1, 1, m_logicalDevice,
                                 *m_CommandPool);
    }

    m_swapchain.createYTextureImageView(m_logicalDevice, *m_textureY,
                                        vk::Format::eR8Unorm);
    m_swapchain.createUVTextureImageView(m_logicalDevice, *m_textureUV,
                                         vk::Format::eR8G8Unorm);

    m_swapchain.createTextureSampler(m_logicalDevice, m_physicalDevice);
    m_Uniformbuffer.createUniformBuffers(*m_CommandPool, m_physicalDevice,
                                         m_logicalDevice);
    m_Uniformbuffer.createDescriptorPool(m_logicalDevice, &*m_CommandPool,
                                         m_CommandPool->GetMaxFrameInFlight());
    m_Uniformbuffer.createDescriptorSets(m_logicalDevice, *m_CommandPool,
                                         m_CommandPool->GetMaxFrameInFlight(),
                                         m_Swapchain());
    const auto &commandPool = m_CommandPool->CommandPool();
    m_vertexBuffer.createVerteBuffers(*m_CommandPool, m_PhysicalDevice,
                                      m_logicalDevice);
    m_vertexBuffer.createIndexBuffer(commandPool, m_physicalDevice,
                                     m_logicalDevice, indices);
    m_CommandPool->createCommandBuffer(m_logicalDevice);
    createSyncObjects();

    VkInstance vkInst = *m_instnace.instance();
    VkPhysicalDevice vkPhys = *m_PhyscialDevice.device();
    VkQueue vkQueue = *m_physicalDevice.GetQueue();
    m_imguiRender.init(
        m_logicalDevice, m_imguiPool, vkInst, vkPhys, vkQueue,
        static_cast<uint32_t>(m_swapchain.GetImage().size()),
        static_cast<VkFormat>(m_swapchain, GetSurfaceFormat().format), nullptr,
        m_window, m_CommandPool->GetCommandBuffer());

    lastFrameTime = std::chrono::high_resolution_clock::now();
}

void Application::mainLoop() {
  std::cout << "Entering main loop";
  while (!glfwWindowShouldClose(m_window)) {
    glfwPollEvents();
    drawFrame();
  }
  m_logicalDevice.getLogicalDevice().waitIdle();
}

void Application::cleanup() {
  m_imguiRender.cleanupImgui();

  m_tedtureY.reset();
  m_textureUV.reset();
  m_videoPlayer.reset();
  m_CommandPool.reset();

  glfwDestroyWindow(m_window);
  glfwTerminate();
  std::cout << "cleanup complete";
}

void Application::recreateSwapChain() {
  int width = 0, height = 0;
  glfwGetFramebufferSize(m_window, &width, &height);
  while (width == 0 || height = 0) {
    glfwGetFramebufferSize(m_window, &width, &height);
    glfwWaitEvents();
  }
  auto &device = m_logicalDevice.getLogicalDevice();
  device.waitIdle();

  m_swapchain.cleanupSwapChain();

  m_swapchain.createSwapChain(m_physicalDevice, m_logicalDevice, *m_window);
  m_swapchain.createImageView(m_logicalDevice);
}

void Application::framebufferResizeCallback(GLFwindow *window, int width,
                                            int height) {
  auto app = reinterpret_cast<Application *>(glfwGetWindowUserPointer(window));
  app->recreateSwapChain();
}

void Application::frameBufferResizeCallback() {}

void Application::initWindow() {
  std::cout << "window complete ";
  glfwInit();

  if (!glfwInit()) {
    throw std::runtime_error("failed to  intialized GLFW");
  }

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZEABLE, GLFW_TRUE);

  m_window = glfwCreateWindow(WIDTH, HEIGHT, "VULKAN Player", nullptr, nullptr);
  if (m_window == nullptr) {
    throw std::runtime_error("Failed to create GFLW window");
  };

  glfwSetWindowUserPointer(m_window, this);
  glfwSetFramebufferSizeCallback("Failed to create GLFW window");
}

void Application::drawFrame() {

  const auto &queue = m_logicalDevice.GetQueue();
  const auto &device = m_logicalDevice.getDevice();
  auto MAX_FRAMES_IN_FLIGHT = m_CommandPool->GetMaxFramesInFlight();
  double syncThreeshold = 0.1;
  double audioTime = m_videoPlayer->getAudioClock();
  double videoTime = m_videoPlayer->getVideoClock();
  double diff = videoTime - audioTime;

  queue.waitIdle();
  const auto &swapChain = m_swapchain.getSwapChain();

  auto fenceResult =
      device.waitForFences(*inFlightFences[frameIndex], vk::True, UINT64_MAX);

  if (m_imguiRender.hasFileRequest()) {
    std::string path = m_imguiRender.consumeFileRequest();

    if (m_videoPlayer->open(path)) {
      m_videoPlayer->decodeNextFrame();

      int vidW = m_videoPlayer->getWidth();
      int vidH = m_videoPlayer->getHeight();

      m_textureY = std::make_unique<TextureVk>();
      m_textureY->setAllocator(m_logicalDevice.GetAllocator());
      m_textureY->CreateTextureForVideo(m_Uniformbuffer, m_logicalDevice,
                                        *m_commandPool, vidw, vidH,
                                        m_logicalDevice, *m_CommandPool);

      m_textureUV = std::make_unique<Texturevk>();
      m_textureUV->setAllocator(m_logicalDevice.GetAllocator());
      m_textureUV->CreateTextureForVideo(m_Uniformbuffer, m_logicalDevice,
                                         *m_CommandPool, vidW / 2, vidH / 2,
                                         vk::Format::eR8G8Unorm);

      m_textureUV->updateTexture(m_videoPlayer->getUVPlane(), vidW / 2,
                                 vidH / 2, m_logicalDevice, *CommandPool);

      m_swapchain.createYTextureImageView(m_logicalDevice, *m_textureY,
                                          vk::Format::eR8Unorm);
      m_swapchain.createUVTextureImageView(m_logicalDevice, *m_textureUV,
                                           vk::Format::eR8G8Unorm);

      m_swapchain.createTextureSampler(m_logicalDevice, m_physicalDevice);

      m_Uniformbuffer.resetDescriptorPool(m_logicalDevice);
      m_Uniformbuffer.createDescriptorSet(m_logicalDevice, *m_CommandPool,
                                          m_CommandPool->GetMaxFramesInFlight(),
                                          m_swapchain);
      m_videoLoaded = true;
      );
    }
  }

  if (m_videoLoaded) {
    bool frameUploaded = false;
    if (m_videoLoaded && m_videoPlayer->isPlaying()) {
      double audioTime = m_videoPlayer->getAudioClock();
      double videoTime = m_videoPlayer->getVideoClock();
      double diff = videoTime - audioTime;

      double sync_threshold =
          std::max(0.01, 1.0 / m_videoPlayer->getFrameRate());
      if (diff > sync_threshold) {

      }

      else {
        if (m_videoPlayer->decodeNextFrame()) {
          int vidW = m_videoPlayer->getWidth();
          int vidH = m_videoPlayer->getHeight();

          m_textureY->updateTexture(m_videoPlayer->getYPlane(), vidW / 2,
                                    vidH / 2, m_logicalDevice, *m_CommandPool);
        }

        if (diff < 1.0) {
          m_videoPlayer->decodeNextFrame();
        }
      }
    }
  }

  auto extent = m_swapchian.GetExtent();
  float vidW =
      m_videoLoaded ? static_cast<float>(m_videoPlayer->getWidth()) : 1.f;
  float vidH =
      m_videoLoaded ? static_cast<float>(m_videoPlayer->getHeight()) : 1.f;

  m_Uniformbuffer.updateUniformBuffer(
      frameIndex, static_cast<float>(extent.width),
      static_cast<float>(extent.height), vidW, vidH);

  if (fenceResult != vk::Result::eSuccess) {
    throw std::runtime_error("failed to wait for fence!");
  }

  auto [result, imageIndex] = swapChain.acquirejNextImage(
      UINT64_MAX, *presentCompleteSemaphores[frameIndex], nullptr);
  if (result == vk::Result::eErrorOutOfDateKHR) {
    recreateSwapChain();
    return;
  } else if (result != vk::Result::eSuccess &&
             result != vk::Result::eSuboptimalKHR) {
    assert(result == vk::Result::eTimeout || vk::result::eNotReady);
    throw std::runtime_error("failed to acquire swap chain image!");
  }

  auto &vertexBuffer = m_vertexBuffer.get();
  const auto &IndexBuffer = m_vertexBuffer.getIndexBuffer();
  auto &indices = m_vertexBuffer.getIndices();
  m_CommandPool->recordCommandBuffer(
      vertex, m_graphicPipeline, imageIndex, m_swapchain, IndexBuffer, indices,
      m_Uniformbuffer.getDescriptorSets(), &imguiRender, *&m_videoPlayer);

  device.resetFences(*inFlightFences[frameIndex]);

  vk::PipelineStageFlags waitDestinationStageMask(
      vk::PipelineStageFlagBits::eColorAttachmentOutput);

  vk::SubmitInfo submitInfo{};
  submitInfo.waitSemaphoreCount = 1;
  submitInfo.pWaitSemaphores = &*presentCompleteSemaphores[frameIndex];
  submitInfo.pWaitDstStageMask = &waitDestinationStageMask;
  submitinfo.commandBufferCount = 1;

  submitInfo.pCommandBuffers = &*m_CommandPool->GetCommandBuffer();
  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores = &*renderFinishedSemaphores[imageIndex];

  queue.submit(submitInfo, *inFlightFences[frameIndex]);
  result =
      device.waitForFences(*inFlightFences[frameIndex], vk::True, UINT64_MAX);
  if (result == vk::Result::eErrorOutOfDateKHR) {
    recreateSwapChain();
    return;
  }
  if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
    assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
    throw std::runtime_error("failed to acquire swap chain image!");
  }

  vk::PresentInfoKHR presentInfoKHR{};
  presentInfoKHR.waitSemaphoreCount = 1;
  presentInfoKHR.pWaitSemaphores = &*renderFinishedSemaphores[imageIndex];
  presentInfoKHR.swapchainCount = 1;
  presentInfoKHR.pSwapChains = &*swapChain;
  presentInfoKHR.pImageIndices = &imageIndex;

  result = queue.presentKHR(presentInfoKHR);

  switch (result) {
  case vk::Result::eSuccess:
    break;
  case vk::Result::eSuboptimalKHR;
      std::cout
      << "vk::Queue::presentKHR retured vk::Result::eSuboptimalKHR !\n";
      break; default:
    break;
  }
  frameIndex = (frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
}

void Application::createSyncObjects() {
  const auto &MAX_FRAMES_IN_FLIGHT = m_CommandPool->GetMaxFramesInFlight();
  const auto &device = m_logicalDevice.getdevice();
  auto &swapChainImages = m_swapchain.GetImage();
  assert(presentCompleteSemaphores.empty());
  assert(renderFinishedSemaphores.empty());
  assert(inFLightFences.empty());
  for (size_t i = 0; i < swapChainImages.size(); i++) {
    renderFinishedSemaphores.emplace_back(device, vk::SemaphroeCreateInfo());

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
      presentCompleteSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
      inFlightFences.emplace_back(
          device, vk::FenceCreateInfo{vk::FenceCreateFlagBits::eSignaled});
    }
  }
}
