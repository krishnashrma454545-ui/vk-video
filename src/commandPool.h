#pragma once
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

  void recordCommandbuffer();

private:
};
