#pragma once
#include "logicalDevice.hpp"
#include <vulkan/vulkan_raii.hpp>

#include <memory>
#include <optional>
#include <vector>

class SwapChain;
class GraphicPipeline;
class VertexBuffer;
class UBObuffer;
class imguiRender;
class videoply;

class CommandPool {
public:
  CommandPool() = default;
  ~CommandPool() = default;

  void Init(LogicalDevice &logicalDevice);
  void createCommandBuffer(LogicalDevice &logicalDevice);

  static void transition_image_layout(vk::raii::CommandBuffer &cmd,
                                      SwapChain &swapchain, uint32_t imageIndex,
                                      vk::ImageLayout old_layout,
                                      vk::ImageLayout new_layout,
                                      vk::AccessFlags2 src_access_mask,
                                      vk::AccessFlags2 dst_access_mask,
                                      vk::PipelineStageFlags2 src_stage_mask,
                                      vk::PipelineStageFlags2 dst_stage_mask);

  void recordCommandbuffer(VertexBuffer &vertexBuffer, GraphicPipeline &graphic,
                           uint32_t imageIndex, SwapChain &swapchain,
                           const UBObuffer &uniformBuffer,
                           imguiRender *imguiRender = nullptr,
                           videoply *videoPlayer = nullptr);

  const vk::raii::CommandBuffer &GetCommandBuffer() const {
    return m_commandBuffer[frameIndex];
  }
  constexpr int GetMaxFrameInFlight() const { return MAX_FRAME_IN_FLIGHT; }
  int GetMaxFramesInFlight() const { return MAX_FRAME_IN_FLIGHT; }
  uint32_t &GetFrameIndex() { return frameIndex; }
  const vk::raii::CommandPool &GetCommandPool() const { return *m_commandPool; }

  void copyBufferToImage(const vk::raii::Buffer &buffer,
                         vk::raii::Image &image, uint32_t width,
                         uint32_t height, LogicalDevice &logicalDev);
  void copyBuffer(const vk::raii::Buffer &srcBuffer,
                  const vk::raii::Buffer &dstBuffer, vk::DeviceSize size,
                  LogicalDevice &logicalDev);

  std::unique_ptr<vk::raii::CommandBuffer>
  beginSingleTimeCommands(LogicalDevice &logicalDev);
  void endSingleTimeCommand(vk::raii::CommandBuffer &commandBuffer,
                            LogicalDevice &logicalDev);

  void transitionImageLayout(const vk::raii::Image &image,
                             vk::ImageLayout oldLayout,
                             vk::ImageLayout newLayout,
                             LogicalDevice &logicalDev);

private:
  uint32_t frameIndex = 0;
  static constexpr int MAX_FRAME_IN_FLIGHT = 2;
  std::optional<vk::raii::CommandPool> m_commandPool;
  std::vector<vk::raii::CommandBuffer> m_commandBuffer;
};
