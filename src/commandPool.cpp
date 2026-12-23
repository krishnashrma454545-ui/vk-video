#include "commandPool.hpp"

#include "GraphicPipeline.hpp"
#include "imguiUi.hpp"
#include "swapchain.hpp"
#include "vertexbuffer.hpp"
#include "video.hpp"

#include <array>
#include <stdexcept>

void CommandPool::Init(LogicalDevice &logicalDevice) {
  vk::CommandPoolCreateInfo poolInfo{};
  poolInfo.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
  poolInfo.queueFamilyIndex = logicalDevice.getQueueIndex();
  m_commandPool.emplace(logicalDevice.getdevice(), poolInfo);
}

void CommandPool::createCommandBuffer(LogicalDevice &logicalDevice) {
  if (!m_commandPool.has_value()) {
    throw std::runtime_error("CommandPool used before Init was called");
  }

  vk::CommandBufferAllocateInfo allocInfo{};
  allocInfo.commandPool = *m_commandPool;
  allocInfo.level = vk::CommandBufferLevel::ePrimary;
  allocInfo.commandBufferCount = MAX_FRAME_IN_FLIGHT;

  m_commandBuffer =
      logicalDevice.getdevice().allocateCommandBuffers(allocInfo);
}

void CommandPool::transition_image_layout(
    vk::raii::CommandBuffer &cmd, SwapChain &swapchain, uint32_t imageIndex,
    vk::ImageLayout old_layout, vk::ImageLayout new_layout,
    vk::AccessFlags2 src_access_mask, vk::AccessFlags2 dst_access_mask,
    vk::PipelineStageFlags2 src_stage_mask,
    vk::PipelineStageFlags2 dst_stage_mask) {
  auto &swapChainImages = swapchain.getImage();

  vk::ImageMemoryBarrier2 barrier{};
  barrier.srcStageMask = src_stage_mask;
  barrier.srcAccessMask = src_access_mask;
  barrier.dstStageMask = dst_stage_mask;
  barrier.dstAccessMask = dst_access_mask;
  barrier.oldLayout = old_layout;
  barrier.newLayout = new_layout;
  barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.image = swapChainImages[imageIndex];
  barrier.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
  barrier.subresourceRange.baseMipLevel = 0;
  barrier.subresourceRange.levelCount = 1;
  barrier.subresourceRange.baseArrayLayer = 0;
  barrier.subresourceRange.layerCount = 1;

  vk::DependencyInfo dependencyInfo{};
  dependencyInfo.dependencyFlags = {};
  dependencyInfo.imageMemoryBarrierCount = 1;
  dependencyInfo.pImageMemoryBarriers = &barrier;

  cmd.pipelineBarrier2(dependencyInfo);
}

void CommandPool::transitionImageLayout(const vk::raii::Image &image,
                                        vk::ImageLayout oldLayout,
                                        vk::ImageLayout newLayout,
                                        LogicalDevice &logicalDev) {
  auto commandBuffer = beginSingleTimeCommands(logicalDev);

  vk::ImageMemoryBarrier2 barrier{};
  barrier.oldLayout = oldLayout;
  barrier.newLayout = newLayout;
  barrier.image = *image;
  barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
  barrier.subresourceRange.baseMipLevel = 0;
  barrier.subresourceRange.levelCount = 1;
  barrier.subresourceRange.baseArrayLayer = 0;
  barrier.subresourceRange.layerCount = 1;

  if (oldLayout == vk::ImageLayout::eUndefined &&
      newLayout == vk::ImageLayout::eTransferDstOptimal) {
    barrier.srcAccessMask = {};
    barrier.dstAccessMask = vk::AccessFlagBits2::eTransferWrite;
    barrier.srcStageMask = vk::PipelineStageFlagBits2::eTopOfPipe;
    barrier.dstStageMask = vk::PipelineStageFlagBits2::eTransfer;
  } else if (oldLayout == vk::ImageLayout::eTransferDstOptimal &&
             newLayout == vk::ImageLayout::eShaderReadOnlyOptimal) {
    barrier.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
    barrier.dstAccessMask = vk::AccessFlagBits2::eShaderRead;
    barrier.srcStageMask = vk::PipelineStageFlagBits2::eTransfer;
    barrier.dstStageMask = vk::PipelineStageFlagBits2::eFragmentShader;
  } else if (oldLayout == vk::ImageLayout::eShaderReadOnlyOptimal &&
             newLayout == vk::ImageLayout::eTransferDstOptimal) {
    barrier.srcAccessMask = vk::AccessFlagBits2::eShaderRead;
    barrier.dstAccessMask = vk::AccessFlagBits2::eTransferWrite;
    barrier.srcStageMask = vk::PipelineStageFlagBits2::eFragmentShader;
    barrier.dstStageMask = vk::PipelineStageFlagBits2::eTransfer;
  } else if (oldLayout == vk::ImageLayout::eUndefined &&
             newLayout == vk::ImageLayout::eShaderReadOnlyOptimal) {
    barrier.srcAccessMask = {};
    barrier.dstAccessMask = vk::AccessFlagBits2::eShaderRead;
    barrier.srcStageMask = vk::PipelineStageFlagBits2::eTopOfPipe;
    barrier.dstStageMask = vk::PipelineStageFlagBits2::eFragmentShader;
  } else {
    throw std::invalid_argument("unsupported layout transition");
  }

  vk::DependencyInfo dependencyInfo{};
  dependencyInfo.imageMemoryBarrierCount = 1;
  dependencyInfo.pImageMemoryBarriers = &barrier;
  commandBuffer->pipelineBarrier2(dependencyInfo);

  endSingleTimeCommand(*commandBuffer, logicalDev);
}

void CommandPool::recordCommandbuffer(VertexBuffer &vertexBuffer,
                                      GraphicPipeline &graphic,
                                      uint32_t imageIndex, SwapChain &swapchain,
                                      const UBObuffer &uniformBuffer,
                                      imguiRender *uiRender,
                                      videoply *videoPlayer) {
  auto &cmd = m_commandBuffer[frameIndex];

  cmd.begin({});

  transition_image_layout(cmd, swapchain, imageIndex,
                          vk::ImageLayout::eUndefined,
                          vk::ImageLayout::eColorAttachmentOptimal, {},
                          vk::AccessFlagBits2::eColorAttachmentWrite,
                          vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                          vk::PipelineStageFlagBits2::eColorAttachmentOutput);

  vk::ClearValue clearColor{};
  clearColor.color = vk::ClearColorValue(std::array<float, 4>{0.0f, 0.0f,
                                                              0.0f, 1.0f});

  const auto &swapChainImageViews = swapchain.getImageView();
  const auto extent = swapchain.getExtent();

  vk::RenderingAttachmentInfo attachmentInfo{};
  attachmentInfo.imageView = *swapChainImageViews[imageIndex];
  attachmentInfo.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
  attachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
  attachmentInfo.storeOp = vk::AttachmentStoreOp::eStore;
  attachmentInfo.clearValue = clearColor;

  vk::RenderingInfo renderingInfo{};
  renderingInfo.renderArea.offset = vk::Offset2D{0, 0};
  renderingInfo.renderArea.extent = extent;
  renderingInfo.layerCount = 1;
  renderingInfo.colorAttachmentCount = 1;
  renderingInfo.pColorAttachments = &attachmentInfo;

  cmd.beginRendering(renderingInfo);

  cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, *graphic.GetPipeline());

  vk::Viewport viewport{};
  viewport.x = 0.0f;
  viewport.y = 0.0f;
  viewport.width = static_cast<float>(extent.width);
  viewport.height = static_cast<float>(extent.height);
  viewport.minDepth = 0.0f;
  viewport.maxDepth = 1.0f;
  cmd.setViewport(0, viewport);

  vk::Rect2D scissor{};
  scissor.offset = vk::Offset2D{0, 0};
  scissor.extent = extent;
  cmd.setScissor(0, scissor);

  cmd.bindVertexBuffers(0, *vertexBuffer.get(),
                        std::array<vk::DeviceSize, 1>{0});
  cmd.bindIndexBuffer(*vertexBuffer.getIndexBuffer(), 0,
                      vk::IndexType::eUint16);

  const auto &descriptorSets = uniformBuffer.getDescriptorSets();
  cmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics,
                         *graphic.GetPipelineLayout(), 0,
                         *descriptorSets[frameIndex], nullptr);

  cmd.drawIndexed(static_cast<uint32_t>(vertexBuffer.getIndices().size()), 1,
                  0, 0, 0);

  if (uiRender != nullptr && videoPlayer != nullptr) {
    uiRender->RenderImgui(cmd, static_cast<float>(extent.width),
                          static_cast<float>(extent.height), *videoPlayer);
  }

  cmd.endRendering();

  transition_image_layout(cmd, swapchain, imageIndex,
                          vk::ImageLayout::eColorAttachmentOptimal,
                          vk::ImageLayout::ePresentSrcKHR,
                          vk::AccessFlagBits2::eColorAttachmentWrite, {},
                          vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                          vk::PipelineStageFlagBits2::eNone);
  cmd.end();
}

void CommandPool::copyBufferToImage(const vk::raii::Buffer &buffer,
                                    vk::raii::Image &image, uint32_t width,
                                    uint32_t height, LogicalDevice &logicalDev) {
  auto commandBuffer = beginSingleTimeCommands(logicalDev);

  vk::BufferImageCopy region{};
  region.bufferOffset = 0;
  region.bufferRowLength = 0;
  region.bufferImageHeight = 0;
  region.imageSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;
  region.imageSubresource.mipLevel = 0;
  region.imageSubresource.baseArrayLayer = 0;
  region.imageSubresource.layerCount = 1;
  region.imageOffset = vk::Offset3D{0, 0, 0};
  region.imageExtent = vk::Extent3D{width, height, 1};

  commandBuffer->copyBufferToImage(*buffer, *image,
                                   vk::ImageLayout::eTransferDstOptimal,
                                   region);
  endSingleTimeCommand(*commandBuffer, logicalDev);
}

void CommandPool::copyBuffer(const vk::raii::Buffer &srcBuffer,
                             const vk::raii::Buffer &dstBuffer,
                             vk::DeviceSize size, LogicalDevice &logicalDev) {
  auto commandBuffer = beginSingleTimeCommands(logicalDev);

  vk::BufferCopy region{};
  region.srcOffset = 0;
  region.dstOffset = 0;
  region.size = size;
  commandBuffer->copyBuffer(*srcBuffer, *dstBuffer, region);

  endSingleTimeCommand(*commandBuffer, logicalDev);
}

std::unique_ptr<vk::raii::CommandBuffer>
CommandPool::beginSingleTimeCommands(LogicalDevice &logicalDev) {
  if (!m_commandPool.has_value()) {
    throw std::runtime_error("CommandPool used before Init was called");
  }

  vk::CommandBufferAllocateInfo allocInfo{};
  allocInfo.commandPool = *m_commandPool;
  allocInfo.level = vk::CommandBufferLevel::ePrimary;
  allocInfo.commandBufferCount = 1;

  auto buffers =
      logicalDev.getdevice().allocateCommandBuffers(allocInfo);
  auto commandBuffer =
      std::make_unique<vk::raii::CommandBuffer>(std::move(buffers.front()));

  vk::CommandBufferBeginInfo beginInfo{};
  beginInfo.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit;
  commandBuffer->begin(beginInfo);
  return commandBuffer;
}

void CommandPool::endSingleTimeCommand(vk::raii::CommandBuffer &commandBuffer,
                                       LogicalDevice &logicalDev) {
  commandBuffer.end();

  vk::SubmitInfo submitInfo{};
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &*commandBuffer;

  auto &queue = logicalDev.GetQueue();
  queue.submit(submitInfo, nullptr);
  queue.waitIdle();
}
