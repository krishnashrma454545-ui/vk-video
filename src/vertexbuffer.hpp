#pragma once
#include "logicalDevice.hpp"
#include "vulkan/vulkan.hpp"
#include <array>
#include <cstddef>
#include <glm/glm.hpp>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>
struct Vertex {
  glm::vec2 pos;
  glm::vec3 color;
  glm::vec2 texCoord;

  static vk::VertexInputBindingDescription getBindingDescription() {
    return {.binding = 0,
            .stride = sizeof(Vertex),
            .inputRate = vk::VertexInputRate::eVertex};
  };

  static std::array<vk::VertexInputAttributeDescription, 3>
  getAttributeDescriptions() {
    return {{{.location = 0,
              .binding = 0,
              .format = vk::Format::eR32G32Sfloat,
              .offset = offsetof(Vertex, pos)},
             {.location = 1,
              .binding = 0,
              .format = vk::Format::eR32G32B32Sfloat,
              .offset = offsetof(Vertex, color)},
             {.location = 2,
              .binding = 0,
              .format = vk::Format::eR32G32Sfloat,
              .offset = offsetof(Vertex, texCoord)}}};
  }
};

const std::vector<Vertex> vertices = {{{0.0f, -0.0f}, {1.0f, 0.0f, 0.0f}},
                                      {{0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}},
                                      {{-0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}}};

class VertexBuffer {
public:
  VertexBuffer();
  ~VertexBuffer();

  uint32_t findMemoryType(uint32_t typefilter,
                          vk::MemoryPropertyFlags properties,
                          vk::PhysicalDevice physicaldevice);
  void createVertexBuffer(const vk::raii::CommandPool &commandPool,
                          vk::PhysicalDevice &physicaldev, vk::Device &device,
                          const std::vector<Vertex> &vertices);
  void createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage,
                    VmaMemoryUsage memeoryUsage, vk::raii::Buffer &buffer,
                    vk::raii::Buffer & dstBuffer & dstbuffer,
                    vk::DeviceSize size);
  vk::raii::Buffer &get() { return vertexBuffer; }
  void copyBuffer(const vk::raii::CommandPool &commandPool, vk::Device &device,
                  vk::raii::Buffer &srcBuffer, vk::raii::Buffer &dstBuffer,
                  vk::DeviceSize size);
  void createIndexBuffer(const vk::raii::CommandPool &commandPool,
                         vk::PhysicalDevice &physicalDevice, vk::Device &device,
                         const std::vector<uint16_t> &indices);

private:
  const std::vector<uint16_t> m_indices;

  vk::raii::Buffer vertexBuffer = nullptr;
  VmaAllocation vertexBufferAllocation = nullptr;

  vk::raii::Buffer indexBuffer = nullptr;
  VmaAllocation indexBufferAllocation = nullptr;

  VmaAllocator m_allocator = nullptr;
  uint32_t vertexBufferSize;
};

struct UnifromBufferObject {
  glm::mat4 model;
  glm::mat4 view;
  glm::mat4 proj;
};

class UBObuffer {
public:
  void createDescriptorSetLayout(LogicalDevice &logicaldev,
                                 uint32_t MAX_FRAMES_IN_FLIGHT);
  void createUniformBuffers(CommandPool &m_commandPool,
                            PhysicalDevice &physicalDev,
                            LogicalDevice &logicalDev);

  void updateUniformBuffer(uint32_t currentImage, float windowWidth,
                           float windowHeight, float videoWidth,
                           float videoHeight);

  ~UBObuffer();

  const vk::raii::DescriptorSetLayout &getDescriptorSet() const {
    return descriptorSetLayout;
  }

  const UnifromBufferObject &getUBO() const { return ubo; }
  void createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage,
                    VmaMemoryUsage memoryUsage, vk::raii::Buffer &buffer,
                    VmaAllocation &allocation, LogicalDevice &logicalDev);

  uint32_t findMemoryType(uint32_t typeFilter,
                          vk::MemorypropertyFlags properties,
                          PhysicalDevice physicalDevice);

  void createDescriptorPool(LogicalDevice &logicalDev,
                            const CommandPool &commandPool,
                            uint32_t MAX_FRAMES_IN_FLIGHT);
  void createDescriptorSets(LogicalDevice &logicalDev, const CommandPool,
                            uint32_t MAX_FRAMES_IN_FLIGHT,
                            const Swapchain &swapchain);

  void resetDescriptorPool(LogicalDevice &logicalDev);

private:
  vk::raii::DescriptorSetLayout descriptorSetLayout = nullptr;
  vk::raii::PipelineLayout pipelineLayout = nullptr;

  vk::raii::Buffer indexBuffer = nullptr;
  VmaAllocation indexBufferAllocation = nullptr;

  vk::raii::DescriptorPool descriptorPool = nullptr;
  std::vector<vk::raii::DescriptorSet> descriptorSets;

  UniformBufferObject ubo{};

  std::vector<vk::raii::Buffer> uniformBuffer;
  std::vector<VmaAllocation> uniformBuffersAllocation;
  std::vector<void *> uniformBuffersMapped;

  VmaAllocator m_allocator = nullptr;

public:
  const std::vector<vk::raii::DescriptorSet> &getDescriptorSets() const {
    return descriptorSets;
  };
};
