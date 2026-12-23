#include "vertexbuffer.hpp"

#include "commandPool.hpp"

#include <cstring>
#include <stdexcept>

namespace {
template <typename Handle>
void destroyVmaBuffer(VmaAllocator allocator, Handle &buffer,
                      VmaAllocation allocation) {
  if (*buffer != nullptr) {
    const auto raw = *buffer;
    buffer.release();
    vmaDestroyBuffer(allocator, raw, allocation);
  }
}
} // namespace

VertexBuffer::~VertexBuffer() {
  if (m_allocator != nullptr) {
    destroyVmaBuffer(m_allocator, vertexBuffer, vertexBufferAllocation);
    destroyVmaBuffer(m_allocator, indexBuffer, indexBufferAllocation);
  }
}

void VertexBuffer::createBuffer(VmaAllocator allocator,
                                vk::raii::Device &device, vk::DeviceSize size,
                                vk::BufferUsageFlags usage,
                                VmaMemoryUsage memoryUsage,
                                vk::raii::Buffer &buffer,
                                VmaAllocation &allocation) {
  VkBufferCreateInfo bufferInfo{};
  bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  bufferInfo.size = size;
  bufferInfo.usage = static_cast<VkBufferUsageFlags>(usage);
  bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

  VmaAllocationCreateInfo allocInfo{};
  allocInfo.usage = memoryUsage;

  VkBuffer rawBuffer = VK_NULL_HANDLE;
  if (vmaCreateBuffer(allocator, &bufferInfo, &allocInfo, &rawBuffer,
                      &allocation, nullptr) != VK_SUCCESS) {
    throw std::runtime_error("VertexBuffer: failed to create buffer via VMA");
  }

  buffer = vk::raii::Buffer(device, rawBuffer);
}

void VertexBuffer::init(LogicalDevice &logicalDevice, CommandPool &commandPool,
                        const std::vector<Vertex> &vertices,
                        const std::vector<uint16_t> &indices) {
  m_allocator = logicalDevice.GetAllocator();
  auto &device = logicalDevice.getdevice();
  m_indices = indices;

  const vk::DeviceSize vertexSize = sizeof(Vertex) * vertices.size();
  const vk::DeviceSize indexSize = sizeof(uint16_t) * indices.size();

  vk::raii::Buffer vertexStaging{nullptr};
  VmaAllocation vertexStagingAllocation = nullptr;
  createBuffer(m_allocator, device, vertexSize,
               vk::BufferUsageFlagBits::eTransferSrc,
               VMA_MEMORY_USAGE_CPU_ONLY, vertexStaging,
               vertexStagingAllocation);

  void *vertexData = nullptr;
  vmaMapMemory(m_allocator, vertexStagingAllocation, &vertexData);
  std::memcpy(vertexData, vertices.data(), static_cast<size_t>(vertexSize));
  vmaUnmapMemory(m_allocator, vertexStagingAllocation);

  createBuffer(m_allocator, device, vertexSize,
               vk::BufferUsageFlagBits::eTransferDst |
                   vk::BufferUsageFlagBits::eVertexBuffer,
               VMA_MEMORY_USAGE_GPU_ONLY, vertexBuffer,
               vertexBufferAllocation);

  commandPool.copyBuffer(vertexStaging, vertexBuffer, vertexSize,
                         logicalDevice);

  destroyVmaBuffer(m_allocator, vertexStaging, vertexStagingAllocation);

  vk::raii::Buffer indexStaging{nullptr};
  VmaAllocation indexStagingAllocation = nullptr;
  createBuffer(m_allocator, device, indexSize,
               vk::BufferUsageFlagBits::eTransferSrc,
               VMA_MEMORY_USAGE_CPU_ONLY, indexStaging,
               indexStagingAllocation);

  void *indexData = nullptr;
  vmaMapMemory(m_allocator, indexStagingAllocation, &indexData);
  std::memcpy(indexData, indices.data(), static_cast<size_t>(indexSize));
  vmaUnmapMemory(m_allocator, indexStagingAllocation);

  createBuffer(m_allocator, device, indexSize,
               vk::BufferUsageFlagBits::eTransferDst |
                   vk::BufferUsageFlagBits::eIndexBuffer,
               VMA_MEMORY_USAGE_GPU_ONLY, indexBuffer,
               indexBufferAllocation);

  commandPool.copyBuffer(indexStaging, indexBuffer, indexSize, logicalDevice);
  destroyVmaBuffer(m_allocator, indexStaging, indexStagingAllocation);
}

UBObuffer::~UBObuffer() {
  if (m_allocator != nullptr) {
    for (size_t i = 0; i < uniformBuffers.size(); ++i) {
      destroyVmaBuffer(m_allocator, uniformBuffers[i],
                       uniformBufferAllocations[i]);
    }
  }
}

void UBObuffer::createDescriptorSetLayout(LogicalDevice &logicalDevice) {
  auto &device = logicalDevice.getdevice();

  std::array<vk::DescriptorSetLayoutBinding, 3> bindings{};
  bindings[0].binding = 0;
  bindings[0].descriptorType = vk::DescriptorType::eUniformBuffer;
  bindings[0].descriptorCount = 1;
  bindings[0].stageFlags = vk::ShaderStageFlagBits::eVertex;

  bindings[1].binding = 1;
  bindings[1].descriptorType = vk::DescriptorType::eCombinedImageSampler;
  bindings[1].descriptorCount = 1;
  bindings[1].stageFlags = vk::ShaderStageFlagBits::eFragment;

  bindings[2].binding = 2;
  bindings[2].descriptorType = vk::DescriptorType::eCombinedImageSampler;
  bindings[2].descriptorCount = 1;
  bindings[2].stageFlags = vk::ShaderStageFlagBits::eFragment;

  vk::DescriptorSetLayoutCreateInfo layoutInfo{};
  layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
  layoutInfo.pBindings = bindings.data();

  descriptorSetLayout = vk::raii::DescriptorSetLayout(device, layoutInfo);
}

void UBObuffer::createUniformBuffers(LogicalDevice &logicalDevice,
                                     uint32_t frameCount) {
  m_allocator = logicalDevice.GetAllocator();
  auto &device = logicalDevice.getdevice();

  uniformBuffers.clear();
  uniformBufferAllocations.clear();
  uniformBuffers.reserve(frameCount);
  uniformBufferAllocations.reserve(frameCount);

  for (uint32_t i = 0; i < frameCount; ++i) {
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = sizeof(UniformBufferObject);
    bufferInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;

    VkBuffer rawBuffer = VK_NULL_HANDLE;
    VmaAllocation allocation = nullptr;
    if (vmaCreateBuffer(m_allocator, &bufferInfo, &allocInfo, &rawBuffer,
                        &allocation, nullptr) != VK_SUCCESS) {
      throw std::runtime_error(
          "UBObuffer: failed to create uniform buffer via VMA");
    }

    uniformBuffers.emplace_back(device, rawBuffer);
    uniformBufferAllocations.push_back(allocation);
  }
}

void UBObuffer::createDescriptorPool(LogicalDevice &logicalDevice,
                                     uint32_t frameCount) {
  auto &device = logicalDevice.getdevice();

  std::array<vk::DescriptorPoolSize, 2> poolSizes{};
  poolSizes[0].type = vk::DescriptorType::eUniformBuffer;
  poolSizes[0].descriptorCount = frameCount;
  poolSizes[1].type = vk::DescriptorType::eCombinedImageSampler;
  poolSizes[1].descriptorCount = frameCount * 2;

  vk::DescriptorPoolCreateInfo poolInfo{};
  poolInfo.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;
  poolInfo.maxSets = frameCount;
  poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
  poolInfo.pPoolSizes = poolSizes.data();

  descriptorPool = vk::raii::DescriptorPool(device, poolInfo);
}

void UBObuffer::resetDescriptorPool(LogicalDevice &logicalDevice,
                                    uint32_t frameCount) {
  logicalDevice.waitIdle();
  descriptorSets.clear();
  descriptorPool.clear();
  createDescriptorPool(logicalDevice, frameCount);
}

void UBObuffer::createDescriptorSets(LogicalDevice &logicalDevice,
                                     vk::ImageView yView,
                                     vk::Sampler ySampler,
                                     vk::ImageView uvView,
                                     vk::Sampler uvSampler,
                                     uint32_t frameCount) {
  auto &device = logicalDevice.getdevice();

  std::vector<vk::DescriptorSetLayout> layouts(frameCount,
                                               *descriptorSetLayout);
  vk::DescriptorSetAllocateInfo allocInfo{};
  allocInfo.descriptorPool = *descriptorPool;
  allocInfo.descriptorSetCount = frameCount;
  allocInfo.pSetLayouts = layouts.data();

  descriptorSets = device.allocateDescriptorSets(allocInfo);

  for (uint32_t i = 0; i < frameCount; ++i) {
    vk::DescriptorBufferInfo bufferInfo{};
    bufferInfo.buffer = *uniformBuffers[i];
    bufferInfo.offset = 0;
    bufferInfo.range = sizeof(UniformBufferObject);

    vk::DescriptorImageInfo yImageInfo{};
    yImageInfo.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    yImageInfo.imageView = yView;
    yImageInfo.sampler = ySampler;

    vk::DescriptorImageInfo uvImageInfo{};
    uvImageInfo.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    uvImageInfo.imageView = uvView;
    uvImageInfo.sampler = uvSampler;

    std::array<vk::WriteDescriptorSet, 3> writes{};
    writes[0].dstSet = *descriptorSets[i];
    writes[0].dstBinding = 0;
    writes[0].dstArrayElement = 0;
    writes[0].descriptorCount = 1;
    writes[0].descriptorType = vk::DescriptorType::eUniformBuffer;
    writes[0].pBufferInfo = &bufferInfo;

    writes[1].dstSet = *descriptorSets[i];
    writes[1].dstBinding = 1;
    writes[1].dstArrayElement = 0;
    writes[1].descriptorCount = 1;
    writes[1].descriptorType = vk::DescriptorType::eCombinedImageSampler;
    writes[1].pImageInfo = &yImageInfo;

    writes[2].dstSet = *descriptorSets[i];
    writes[2].dstBinding = 2;
    writes[2].dstArrayElement = 0;
    writes[2].descriptorCount = 1;
    writes[2].descriptorType = vk::DescriptorType::eCombinedImageSampler;
    writes[2].pImageInfo = &uvImageInfo;

    device.updateDescriptorSets(writes, {});
  }
}

void UBObuffer::updateUniformBuffer(uint32_t currentImage, float windowWidth,
                                    float windowHeight, float videoWidth,
                                    float videoHeight) {
  if (windowWidth <= 0.0f || windowHeight <= 0.0f || videoWidth <= 0.0f ||
      videoHeight <= 0.0f) {
    return;
  }

  const float windowAspect = windowWidth / windowHeight;
  const float videoAspect = videoWidth / videoHeight;

  UniformBufferObject ubo{};
  ubo.model = glm::mat4(1.0f);
  if (windowAspect > videoAspect) {
    ubo.model[0][0] = videoAspect / windowAspect;
  } else {
    ubo.model[1][1] = windowAspect / videoAspect;
  }
  ubo.view = glm::mat4(1.0f);
  ubo.proj = glm::mat4(1.0f);
  ubo.proj[1][1] *= -1.0f;

  void *data = nullptr;
  vmaMapMemory(m_allocator, uniformBufferAllocations[currentImage], &data);
  std::memcpy(data, &ubo, sizeof(ubo));
  vmaUnmapMemory(m_allocator, uniformBufferAllocations[currentImage]);
}
