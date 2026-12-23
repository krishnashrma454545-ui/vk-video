#pragma once
#include "logicalDevice.hpp"
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan_raii.hpp>

#include <optional>
#include <vector>

class device;
class SwapChain;
class GraphicPipeline;

class CommandPool {
public:
  CommandPool() = default;
  void Init(device &device);
  void createCommandBuffer(device &device);
  static void transition_image_layout(auto &cmd, SwapChain &swapchain,
                                      uint32_t imageIndex,
                                      vk::ImageLayout old_layout,
                                      vk::ImageLayout new_layout,
                                      vk::AccessFlags2 src_access_mask,
                                      vk::AccessFlags2 dst_access__mask,
                                      vk::PipelineStageFlags2 src_stage_mask,
                                      vk::PipelineStageFlags2 dst_stage_mask);

  void recordCommandbuffer(
      vk::raii::Buffer &vertexBuffer, GraphicPipeline &graphic,
      uint32_t imageIndex, Swapchain &swapchain,
      const vk::raii::Buffer &IndexBuffer, const std::vector<uint16_t> &indices,
      const std::vector<vk::raii::DescriptorSet> &descirptorSets,
      class ImguiRender *imguirender = nullptr,
      class VideoPlayer *m_videoplayer = nullptr);
  const vk::raii::CommandBuffer &GetCommandBuffer() const {
    return m_commandBuffer[frameIndex];
  }
  constexpr int GetMaxFrameInFlight() const { return MAX_FRAME_IN_FLIGHT; }
  uint32_t &GetFrameIndex() { return frameIndex; }
  const vk::raii::CommandPool &GetCommandPool() const { return *m_commandPool; }

  void copyBufferToImage(const vk::raii::CommandBuffer &buffer,
                         vk::raii::Image &image, uint32_t width,
                         uint32_t height, LogicalDevice &logicalDev);

  std::unique_ptr<vk::raii::CommandBuffer>
  beginSingleTimeCommands(LogicalDevice &logicaldev);
  void endSingleTimeCommand(vk::raii::CommandBuffer &commandbuffer,
                            LogicalDevice &logicalDev);

  void transitionImageLayout(const vk::raii::Image &image,
                             vk::ImageLayout oldLayout,
                             vk::ImageLayout newLayout,
                             LogicalDevice &logicaldev);

private:
  uint32_t frameIndex = 0;
  static constexpr int MAX_FRAME_IN_FLIGHT = 2;
  std::optional<vk::raii::CommandPool> m_commandPool;

  std::vector<vk::raii::CommandBuffer> m_commandBuffer;
};
