#include "commandPool.hpp"
#include "GraphicPipeline.hpp"
#include "logicalDevice.hpp"
#include "swapchain.hpp"
#include "utils.h"

void CommandPool::Init(LogicalDevice &device) {
  const auto &queueIndex = Device.getQueueIndex();

  vk::CommandPoolCreateInfo poolInfo{};
}
