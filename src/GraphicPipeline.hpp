#pragma once
#include "logicalDevice.hpp"
#include "swapchain.hpp"

class GraphicPipeline {
public:
  GraphicPipeline() = default;
  ~GraphicPipeline() = default;

  void init(LogicalDevice &logicalDevice, SwapChain &swapChain,
            vk::DescriptorSetLayout descriptorSetLayout);

  vk::raii::Pipeline &GetPipeline() { return graphicPipeline; }
  vk::raii::PipelineLayout &GetPipelineLayout() { return pipelineLayout; }

private:
  vk::raii::PipelineLayout pipelineLayout{nullptr};
  vk::raii::Pipeline graphicPipeline{nullptr};
};
