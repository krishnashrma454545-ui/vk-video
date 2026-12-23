#pragma once
#include "logicalDevice.hpp"
#include "vk_mem_alloc.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <vector>

class CommandPool;

struct Vertex {
  glm::vec3 pos;
  glm::vec3 color;
  glm::vec2 texCoord;

  static vk::VertexInputBindingDescription getBindingDescription() {
    vk::VertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(Vertex);
    binding.inputRate = vk::VertexInputRate::eVertex;
    return binding;
  }

  static std::array<vk::VertexInputAttributeDescription, 3>
  getAttributeDescriptions() {
    std::array<vk::VertexInputAttributeDescription, 3> attributes{};
    attributes[0].location = 0;
    attributes[0].binding = 0;
    attributes[0].format = vk::Format::eR32G32B32Sfloat;
    attributes[0].offset = offsetof(Vertex, pos);

    attributes[1].location = 1;
    attributes[1].binding = 0;
    attributes[1].format = vk::Format::eR32G32B32Sfloat;
    attributes[1].offset = offsetof(Vertex, color);

    attributes[2].location = 2;
    attributes[2].binding = 0;
    attributes[2].format = vk::Format::eR32G32Sfloat;
    attributes[2].offset = offsetof(Vertex, texCoord);
    return attributes;
  }
};

class VertexBuffer {
public:
  VertexBuffer() = default;
  ~VertexBuffer();

  void init(LogicalDevice &logicalDevice, CommandPool &commandPool,
            const std::vector<Vertex> &vertices,
            const std::vector<uint16_t> &indices);

  vk::raii::Buffer &get() { return vertexBuffer; }
  const vk::raii::Buffer &getIndexBuffer() const { return indexBuffer; }
  const std::vector<uint16_t> &getIndices() const { return m_indices; }

private:
  void createBuffer(VmaAllocator allocator, vk::raii::Device &device,
                    vk::DeviceSize size, vk::BufferUsageFlags usage,
                    VmaMemoryUsage memoryUsage, vk::raii::Buffer &buffer,
                    VmaAllocation &allocation);

  std::vector<uint16_t> m_indices;
  vk::raii::Buffer vertexBuffer{nullptr};
  VmaAllocation vertexBufferAllocation = nullptr;
  vk::raii::Buffer indexBuffer{nullptr};
  VmaAllocation indexBufferAllocation = nullptr;
  VmaAllocator m_allocator = nullptr;
};

struct UniformBufferObject {
  glm::mat4 model;
  glm::mat4 view;
  glm::mat4 proj;
};

class UBObuffer {
public:
  UBObuffer() = default;
  ~UBObuffer();

  void createDescriptorSetLayout(LogicalDevice &logicalDevice);
  void createUniformBuffers(LogicalDevice &logicalDevice, uint32_t frameCount);
  void createDescriptorPool(LogicalDevice &logicalDevice, uint32_t frameCount);
  void createDescriptorSets(LogicalDevice &logicalDevice, vk::ImageView yView,
                            vk::Sampler ySampler, vk::ImageView uvView,
                            vk::Sampler uvSampler, uint32_t frameCount);
  void resetDescriptorPool(LogicalDevice &logicalDevice, uint32_t frameCount);
  void updateUniformBuffer(uint32_t currentImage, float windowWidth,
                           float windowHeight, float videoWidth,
                           float videoHeight);

  const vk::raii::DescriptorSetLayout &getDescriptorSet() const {
    return descriptorSetLayout;
  }
  const vk::raii::DescriptorSetLayout &getDescriptorSetLayout() const {
    return descriptorSetLayout;
  }
  const std::vector<vk::raii::DescriptorSet> &getDescriptorSets() const {
    return descriptorSets;
  }

private:
  vk::raii::DescriptorSetLayout descriptorSetLayout{nullptr};
  vk::raii::DescriptorPool descriptorPool{nullptr};
  std::vector<vk::raii::DescriptorSet> descriptorSets;
  std::vector<vk::raii::Buffer> uniformBuffers;
  std::vector<VmaAllocation> uniformBufferAllocations;
  VmaAllocator m_allocator = nullptr;
};
