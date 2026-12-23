#include "commandPool.hpp"
#include "GraphicPipeline.hpp"
#include "device.hpp"
#include "logicalDevice.hpp"
#include "swapchain.hpp"
#include "utils.h"
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan_core.h>

void CommandPool::Init(device &device) {
  const auto &queueIndex = Device.getQueueIndex();

  vk::CommandPoolCreateInfo poolInfo{};
  poolInfo.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
  poolInfo.queueFamilyIndex = queueIndex;

  m_commandPool.emplace(device.getdevice(), poolInfo);
}

void CommandPool::createCommandBuffer(device &Device) {
  if (!m_commandPool.has_value()) {
    throw std::runtime_error("CommandPool used before Init was called");
  }

  vk::CommandBufferAllocateInfo allocInfo{};
  allocInfo.commandPool = *m_commandPool;
  allocInfo.level = vk::CommandBufferLevel::ePrimary;
  allocInfo.commandBufferCount = MAX_FRAMES_IN_FLIGHT;

  m_commandBuffer = vk::raii::CommandBuffer(device.getDevice(), allocInfo);
}

void CommandPool::transition_image_layout(
    auto &cmd, Swapchain &swapchain, uint32_t imageIndex,
    vk::ImageLayout old_layout, vk::ImageLayout new_layout,
    vk::AccessFlags2 src_access_mask, vk::AccessFlags2 dst_access_mask,
    vk::PipelineStageFlags2 src_stage_mask,
    vk::PipelineStageFlags2 dst_stage_mask) {
  auto &swapChainImages = swapchain.getImage();

  vk::ImageMemoryBarrier2 barrier = {};
  barrier.srcStageMask = src_stage_mask;
  barrier.srcAccessMask = src_access_mask;
  barrier.dstStageMask = dst_stage_mask;
  barrier.dstAccessMask = dst_access_mask;
  barrier.oldLayout = old_layout;
  barrier.newLayout = new_layout;
  barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.image = swapChainImages[imageIndex];
  barrier.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};

  vk::DependencyInfo dependency_info{};
  dependency_info.dependencyFlags = {};
  dependency_info.imageMemoryBarrierCount = 1;
  dependency_info.pImageMemoryBarriers = &barrier;

  cmd.pipelineBarrier2(dependency_info);
}

void CommandPool::transitionImageLayout(const vk::raii::Image &image,
                                        vk::ImageLayout oldLayout,
                                        vk::ImageLayout newLayout,
                                        device &device)

{
  std::unique_ptr<vk::raii::CommandBuffer> CommandBuffer =
      beginSingleTimeCommands(device.getdevice());

  vk::ImageMemoryBarrier barrier{};
  barrier.oldLayout = oldLayout;
  barrier.newLayout = newLayout;
  barrier.image = image;
  barrier.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};

  vk::PipelineStageFlags sourceStage;
  vk::PipelineStageFlags destinationStage;

  if (oldLayout == vk::ImageLayout::eUndefined &&
      newLayout == vk::ImageLayout::eTransferDstOptimal) {
    barrier.srcAccessMask = {};
    barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

    sourceStage = vk::PipelineStageFlagBits::eTopOfPipe;
    destinationStage = vk::PipelineStageFlagBits::eTransfer;
  } else if (oldLayout == vk::ImageLayout::eTransferDstOptimal &&
             newLayout == vk::ImageLayout::eShaderReadOnlyOptimal) {
    barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
    barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

    sourceStage = vk::PipelineStageFlagBits::eTransfer;
    destinationStage = vk::PipelineStageFlagBits::eFragmentShader;
  } else if (oldLayout == vk::ImageLayout::eUndefined &&
             newLayout == vk::ImageLayout::eShaderReadOnlyOptimal) {
    barrier.srcAccessMask = vk::AccessFlagBits::eShaderRead;
    barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

    sourceStage = vk::PipelineStageFlagBits::eFragmentShader;
    destinationStage = vk::PipelineStageFlagBits::eTransfer;
  } else if (oldLayout == vk::ImageLayout::eUndefined &&
             newLayout == vk::ImageLayout::eShaderReadOnlyOptimal) {
    barrier.srcAccessMask = {};
    barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

    sourceStage = vk::PipelineStageFlagBits::eTopOfPipe;
    destinationStage = vk::PipelineStageFlagBits::eFragmentShader;
  } else {
    throw std::invalid_argument("unsupported layout transition");
  }

  CommandBuffer->pipelineBarrier(sourceStage, destinationStage, {}, {}, nullptr,
                                 barrier);
  endSingleTimeCommand(*CommandBuffer, device.getDevice());
}

void CommandPool::recordCommandbuffer(
    vk::raii::Buffer &vertexBuffer, GraphicPipeline &grapic,
    uint32_t imageIndex, SwapChain &swapchain,
    const vk::raii::Buffer &Indexbuffer, const std::vector<uint16_t> &indices,
    const std::vector<vk::raii::DescriptorSet> &descirptorSets,
    ImguiRender *imageRender, VideoPlayer *m_videoplayer) {

  const auto &pipelineLayout = grapic.GetPipelineLayout();
  auto &cmd = m_commandBuffer[frameIndex];

  cmd.begin({});

  transition_image_layout(cmd, swapchain, imageIndex,
                          vk::ImageLayout::eUndefined,
                          vk::ImageLayout::eColorAttachmentOptimal, {},
                          vk::AccessFlagBits2::eColorAttachmentWrite,
                          vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                          vk::PipelineStageFlagBits2::eColorAttachmentOutput);

  vk::ClearValue clearColor =
      vk::ClearColorValue(std::array<float, 4>{0.0f, 0.0f, 0.0f, 1.0f});

  const auto &swapChainImageView = swapChain.GetImageView();
  vk::RenderingAttachmentInfo attachmentInfo{};
  attachmentInfo.imageView = swapChainImageView[imageIndex];
  attachmentInfo.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
  attachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
  attachmentInfo.storeOp = vk::AttachmentStoreOp::eStore;
  attachmentInfo.clearValue = clearColor;

  vk::RenderingInfo renderingInfo{};
  VkOffset2D offset = {0, 0};
  VkExtent2D extent = swapchain.GetExtent();

  renderingInfo.renderArea.offset = offset;
  renderingInfo.renderArea.extent = extent;
  renderingInfo.layerCount = 1;
  renderingInfo.colorAttachmentCount = 1;
  renderingInfo.pColorAttachments = &attachmentInfo;

  cmd.beginRendering(renderingInfo);
  cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, graphic.GetPipeline());
  cmd.setViewport(
      0, vk::Viewport(0, 0, (float)extent.width, (float)extent.height, 0, 1));
  cmd.setScissor(0, vk::Rect2D({0, 0}, extent));

  cmd.bindVertexBuffers(0, *vertexBuffer, std::array<vk::DeviceSize, 1>{0});

  cmd.bindIndexBuffer(*IndexBuffer, 0, vk::IndexType::eUint16);

  cmd.bindDescriptorSets(vk::PipelieBindPoint::eGraphics, pipelineLayout, 0,
                         *descriptorSets[frameIndex], nullptr);
  cmd.drawIndexed(static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);

  if (imguiRender) {
    imguiRender->RenderImgui(cmd, (float)extent.width, (float)extent.height,
                             *m_videoplayer);
  }
  cmd.endRendering();

  transition_image_layout(cmd, swapchain, imageIndex,
                          vk::ImageLayout::eColorAttachmentOptimal,
                          vk::ImageLayout::ePresentSrcKHR,
                          vk::AccessFlagBit2::eColorAttachmentWrite, {},
                          vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                          vk::PipelineStageFlagBits2::eNone);
  cmd.end();
}
