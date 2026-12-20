#include "vertexbuffer.hpp"
#include "logicalDevice.hpp"
#include "physicaldevice.hpp"
#include "utils.hpp"
#include <cstring>
#include <libavcodec/avcodec.h>
#include <stdexcept>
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
