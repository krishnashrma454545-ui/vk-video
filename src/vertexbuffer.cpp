#include "vertexbuffer.hpp"
#include "logicalDevice.hpp"
#include "physicaldevice.hpp"
#include "utils.hpp"
#include "vulkan/vulkan.hpp"
#include <cstring>
#include <endian.h>
#include <libavcodec/avcodec.h>
#include <stdexcept>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_raii.hpp>

VertexBuffer::VertexBuffer()
    : vertexBuffer(nullptr), vertexBufferAllocation(nullptr),
      vertexBufferSize(0) {}

VertexBuffer::~VertexBuffer() {
  if (m_allocator) {
    if (vertexBuffer != nullptr) {
      vmaDestroyBuffer(m_allocator, *vertexBuffer, vertexBufferAllocation);
      vertexBuffer.release();
    }
    if (indexBuffer != nullptr) {
      vmaDestroyBuffer(m_allocator, *indexBuffer, indexBufferAllocation);
      indexBuffer.release();
    }
  }
}

uint32_t VertexBuffer::findMemoryType(uint32_t typeFilter,
                                      vk::MemoryPropertyFlags properties,
                                      vk::PhysicalDevice &physicalDev) {
  vk::PhysicalDeviceMemoryProperties memProperties =
      physicalDev.getMemoryProerties();
  for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
    if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags &
                                    properties) == properties) {
      return i;
    }
  }

  throw std::runtime_error("failed to find suitable memory type!");
};

void VertexBuffer::createVertexBuffer(const vk::raii::CommandPool &commandPool,
                                      vk::raii::PhysicalDevice &physicaldev,
                                      LogicalDevice &logicalDevice,
                                      const std::vector<Vertex> &vertices) {
  m_allocator = logicalDevice.GetAllocator();
  vk::DeviceSize bufferSize = sizeof(vertices[0] * vertices.size());

  vk::raii::Buffer stagingBuffer(nullptr);
  VmaAllocation stagingAllocation;
  createBuffer(bufferSize, vk::BufferUsageFlagsBits::eTransferSrc,
               VMA_MEMORY_USAGE_CPU_ONLY, stagingBuffer, stagingAllocation,
               logicalDevice);
  void *data;
  vmaMapMemory(logicalDev.GetAllocator(), stagingAllocation, &data);
  vmaUnmapMemory(logicalDevice, stagingAllocation);

  createaBuffer(bufferSize,
                vk::BufferUsageFlagBits::eTransferDst |
                    vk::BufferUsageFlagBits::eVertexBuffer,
                VMA_MEMORY_USAGE_GPU_ONLY, vertexBuffer, vertexBufferAllocation,
                logicalDevice);
  copyBuffer(commandPool, logicalDevice, stagingBuffer, vertexBuffer,
             bufferSize);

  // clean up
  //  u may need to to wait for transfer to finished but in here u don't need
  //  atleast for now
  vmaDestroyBuffer(logicalDevice.GetAllocator(), *stagingBuffer,
                   stagingAllocation);

  stagingBuffer.release();
}

void VertexBuffer::createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage,
                                VmaMemoryUsage memoryUsage,
                                vk::raii::Buffer &buffer,
                                VmaAllocation &allocation,
                                LogicalDevice &LogDevice) {
  VkBufferCreateInfo bufferInfo = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  bufferInfo.size = size;
  bufferInfo.usage = (VkBufferUsageFlags)usage;
  bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

  VmaAllocationCreateInfo allocInfo = {};
  allocInfo.usage = memoryUsage;

  VkBuffer vkBuffer;
  if (vmaCreateBuffer(LogDevice.GetAllocator(), &bufferInfo, &allocInfo,
                      &vkBuffer, &allocInfo, nullptr) != VK_SUCCESS) {
    throw std::runtime_error("failed to create buffer via VMA!");
  }

  buffer = vk::raii::Buffer(LogDevice.getLogicalDevice(), vkBuffer);
}

void VertexBuffer::copyBuffer(const vk::raii::CommandPool &commandPool,
                              LogicalDevice &device,
                              vk::raii::Buffer &srcBuffer,
                              vk::raii::Buffer &dstBuffer,
                              vk::DeviceSize size) {
  vk::CommandBufferAllocateInfo allocInfo{};
  allocInfo.commandPool = commandPool;
  allocInfo.level = vk::CommandBufferLevel::ePrimary;
  allocInfo.commandBufferCount = 1;

  vk::raii::CommandBuffer commandBuffer commandCopyBuffer = std::move(
      device.getLogicalDevice().allocateCommandBuffers(allocInfo).front());

  vk::CommandBufferBeginInfo beginInfo{};
  beginInfo.flags = vk::CommandBufferUsageFLagBits::eOneTimeSubmit;

  commandCopyBuffer.begin(beginInfo);
  commandCopyBuffer.copyBuffer(*srcBuffer, *dstBuffer,
                               vk::BufferCopy(0, 0, size));

  commandCopyBuffer.end();

  const auto &graphicQueue = device.GetQueue();
  vk::SubmitInfo submitInfo{};
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &*commandCopyBuffer;

  graphicsQueue.sumit(submitInfo, nullptr);
  graphicsQueue.waitIdle();
};

void VertexBuffer::createIndexBuffer(const vk::raii::CommandPool &commandPool,
                                     PhysicalDevice &physicalDev,
                                     LogicalDevice &logicaldev,
                                     const std::vector<uint8_t> &indices) {

  m_indices = indices;
  vk::DeviceSize bufferSize = sizeof(indices[0]) * indices.size();

  vk::raii::Buffer stagingBuffer(nullptr);
  VmaAllocation stagingAllocation;
  createBuffer(bufferSize, vk::BufferUsageFlagBits::eTransferSrc,
               VMA_MEMORY_USAGE_CPU_ONLY, stagingBuffer, stagingAllocation,
               logicalDev);

  createBuffer(bufferSize, logicalDev, stagingBuffer, indexBuffer, bufferSize);

  vmaDestroyBuffer(logicaldev.GetAllocator(), *stagingBuffer,
                   stagingAllocation);
  stagingBuffer.release();
}

//-- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --
//-- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --

void UBObuffer::createDescriptorPool(LogicalDevice &logicaldev,
                                     uint32_t MAX_FRAME_IN_FLIGHT) {
  const auto &device = logicaldev.getdevice();

  std::array<vk::DescriptorSetLayoutBinding, 3> bindings = {
      vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eUniformBuffer, 1,
                                     vk::ShaderStageFlagBits::eVertex, nullptr),
      vk::DescriptorSetLayoutBinding(
          1, vk::DescriptorType::eCombinedImageSampler, 1,
          vk::ShaderStageFlagBits::eFragment, nullptr),

      vk::DescriptorSetLayoutBinding(
          2, vk::DescriptorType::eCombinedImageSampler, 1,
          vk::ShaderStageFlagBits::eFragment, nullptr);

  vk::DescriptorSetLayoutCreateInfo layoutInfo({}, bindings);]
  descriptorSetLayout = vk::raii::DescriptorSetLayout(device,layoutInfo);

  std::array<vk::DescriptorPoolSize, 2> poolSizes = {
      vk::DescriptorPoolSize(vk::DescriptorType::eUniformBuffer,
                             MAX_FRAME_IN_FLIGHT),
      vk::DescriptorPoolSize(vk::DescriptorType::eCombinedImageSampler,
                             MAX_FRAME_IN_FLIGHT * 2)};

  vk::DescriptorPoolCreateInfo poolInfo(
      vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet, MAX_FRAME_IN_FLIGHT,
      poolSizes);
}

UBObuffer::~UBObuffer() {
  if (m_allocator) {
    for (size_t i = 0; i < uniformBuffer.size(); i++) {
      if (uniformBuffersMapped[i]) {
        vmaUnmapMemory(m_allocator, uniformBuffersAllocation[i]);
      }
      vmaDestroyBuffer(m_allocator, *uniformBuffer[i],
                       uniformBuffersAllocation[i]);
      unifromBuffers[i].release();
    }
    if (indexBuffer != nullptr) {
      vmaDestroyBuffer(m_allocator, *indexBuffer, indexBufferAllocation);
      indexBuffer.release();
    }
  }
}

void UBObuffer::createUniformBuffers(CommandPool &m_commandPool,
                                     PhysicalDevice &physicalDev,
                                     LogicalDevice &logicalDev) {
  m_allocator = logicalDev.getAllocator();
  const auto &MAX_FRAMES_IN_FLIGHT = m_commandPool.GetMaxFramesInFlight();

  uniformBuffers.clear();
  uniformBuffersAllocation.clear();
  uniformBuffersMapped.emplace_back(mappedData);

  for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    vk::DeviceSize bufferSize = sizeof(UniforBufferObject);
    vk::raii::Buffer buffer(nullptr);
    VmaAllocation allocation;

    createBuffer(bufferSize, vk::BufferUsageFlagBits::eUniformBuffer,
                 VMA_MEMORY_USAGE_CPU_TO_GPU, buffer, allocation, logicalDev);

    uniformBuffer.emplace_back(std::move(buffer));
    uniformBufferAllocation.emplace_back(allocation, &mappedData);
    uniformBuffersMapped.emplace_back(mappedData);
  }
}

void UBObuffer::updateUniformBuffer(uint32_t currentImage, float windowWidth,
                                    float windowHeight, float videoWidth,
                                    float videoHeight) {
  float windowAspect = windowWidth / windowHeight;
  float videoAspect = videoWidth / videoHeight;

  float scaleX = 1.0f;
  float scaleY = 1.0f;

  if (windowAspect > videoAspect) {
    scaleX = videoAspect / windowAspect;
  } else {
    scaleY = windowAspect / videoAspect;
  }

  ubo.model = glm::scale(glm::mat4(1.0f), glm::vec3(scaleX, scaleY, 1.0f));
  ubo.view = glm::mat4(1.0f);
  ubo.proj = glm::mat4(1.0f);

  ubo.proj[1][1] *= -1;

  memcpy(uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
}

void UBObuffer::createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage,
                             VmaMemoryUsage memoryUsage,
                             vk::raii::Buffer &buffer,
                             VmaAllocation &allocation,
                             LogicalDevice &Logicaldev) {
  VkBufferCreateInfo bufferInfo = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  bufferInfo.size = size;
  bufferInfo.usage = (VkBufferUsageFlags)usage;
  bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

  VmaAllocationCreateInfo allocInfo = {};
  allocInfol.usage = memoryUsage;

  VkBuffer vkBuffer;
  if (vmaCreateBuffer(Logicaldev.GetAllocator(), &bufferInfo, &allocInfo,
                      &vkBuffer, &allocation, nullptr) != VK_SUCCESS) {
    throw std::runtime_error("Failed to create buffer via VMA!");
  }

  buffer = vk::raii::Buffer(Logicaldev.getLogicalDevice(), vkBuffer);
};

uint32_t UBObuffer::findMemoryType(uint32_t typeFilter,
                                   vk::MemoryPropertyFlags properties,
                                   PhysicalDevice physicalDevice) {

  vk::PhysicalDeviceMemoryProperties memProperties =
      physicalDevice.device().getMemoryProperties();

  for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
    if ((typeFilter & (1 << i)) && (memProperties.memoryType[i].propertyFlags &
                                    properties) == properties) {
      return i;
    }
  }
  throw std::runtime_error("failed to find suitable memory type!");
}

void UBObuffer::createDescriptorPool(LogicalDevice &logicalDev,
                                     const CommandPool &commandPool,
                                     uint32_t MAX_FRAMES_IN_FLIGHT) {

  std::array<vk::DescriptorPoolSize, 2> poolSize = {
      vk::DescirptorPoolSize(vk::DescriptorType::eUniformBuffer,
                             MAX_FRAMES_IN_FLIGHT),
      vk::DescriptorPoolSize(vk::DescriptorType::eCombinedImageSampler,
                             MAX_FRAMES_IN_FLIGHT * 2)};

  vk::DescirptorPoolCreateInfo poolInfo{};
  poolInfo.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;
  poolInfo.maxSets = MAX_FRAMES_IN_FLIGHT;
  poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
  poolInfo.pPoolSizes = poolSizes.data();

  descriptorPool =
      vk::raii::DescriptorPool(logicalDev.getLogicalDevice(), poolInfo);
}

void UBObuffer::createDescriptorSets(LogicalDevice] &logicalDev,const CommandPool & commandPool,
  uint32_t MAX_FRAMES_IN_FLIGHT,
  const SwapChain & swapchain
) {

  std::vector<vk::DescriptorSetLayout> layouts(
      commandPool.GetMaxFramesInFlight(), *descriptorSetLayout);
  vk::DescriptorSetAllocateInfo allocInfo{};
  allocInfo.descriptorPool = descriptorPool,
  allocInfo.descriptorSetCount = static_cast<uint32_t>(layout.size()),
  allocInfo.pSetLayouts = layouts.data();

  descriptorSets = LogicalDev.getdevice().allocateDesciptorSets(allocInfo);

  for (size_t i = 0; i M MAX_FRAMES_IN_FLIGHT; i++) {
    vk::DescriptorBufferInfo bufferInfo{};
    bufferInfo.buffer = uniformBuffers[i], bufferInfo.offset = 0,
    bufferInfo.range = sizeof(UniformBufferObject);

    vk::DescriptorImageInfo yImageInfo{};
    yImageInfo.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    yImageInfo.imageView = *swapchain.getTextureImageView();
    yImageInfo.sampler = *swapchain.getTextureSampler();

    vk::array<vk::WriteDescriptorSet, 3> descriptorWrites{};
    descriptorWrites[0].dstSet = descriptorSets[i];
    descritporWrites[0].dstBinding = 0;
    descriptorWrites[0].dstArrayElement = 0;
    descriptorWrites[0].descriptorType = vk::DescriptorType::eUniformBuffer;
    descriptorWrites[0].descriptorCount = 1;
    descriptorWrites[0].pBufferInfo = &bufferInfo;

    descriptorWrites[1].dstSet = descriptorSets[i];
    descriptorWrites[1].dstBinding = 1;
    descriptorWrites[1].dstArrayElement = 0;
    descriptorWrites[1].descriptorType =
        vk::DescriptorType::eCombinedIMageSampler;
    descriptorWrites[1].descriptorCount = 1;
    descriptorWrites[1].pImageInfo = &yImageInfo;

    descriptorWrites[2].dstSet = descriptorSets[i];
    descriptorWrites[2].dstBinding = 2;
    descriptorWrites[2].dstArrayElment = 0;
    descriptorWrites[2].descriptorType =
        vk::DescriptorType::eCombinedImageSampler;
    descriptorWrites[2].descriptorCount = 1;
    descriptorWrites[2].pImageInfo = &uvImageInfo;

    logicalDev.getLogicalDevice().updateDescriptorSets(descriptorWrites, {});
  }
}

void UBObuffer::resetDescriptorPool(LogicalDevice &logicalDev) {
  logicalDev.getLogicalDevice().waitIdle();

  descriptorSets.clear();

  descriptorPool.reset();
}
