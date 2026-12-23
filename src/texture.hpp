#pragma once
#include "logicalDevice.hpp"
#include "vk_mem_alloc.h"
#include <vulkan/vulkan_raii.hpp>

class CommandPool;

class vktexture {
public:
  vktexture() = default;
  ~vktexture();

  void CreateTextureForVideo(LogicalDevice &logicalDevice,
                             CommandPool &commandPool, uint32_t width,
                             uint32_t height,
                             vk::Format format = vk::Format::eR8G8B8A8Srgb);
  void updateTexture(const uint8_t *pixels, uint32_t width, uint32_t height,
                     LogicalDevice &logicalDevice, CommandPool &commandPool);

  const vk::raii::Image &getTextureImage() const { return textureImage; }
  const vk::raii::ImageView &getImageView() const { return imageView; }
  const vk::raii::Sampler &getSampler() const { return sampler; }

private:
  static uint32_t bytesPerPixelForFormat(vk::Format format) {
    switch (format) {
    case vk::Format::eR8Unorm:
      return 1;
    case vk::Format::eR8G8Unorm:
      return 2;
    case vk::Format::eR8G8B8A8Srgb:
    case vk::Format::eR8G8B8A8Unorm:
      return 4;
    default:
      return 4;
    }
  }

  vk::raii::Image textureImage{nullptr};
  VmaAllocation textureImageMemoryAlloc = nullptr;
  vk::raii::ImageView imageView{nullptr};
  vk::raii::Sampler sampler{nullptr};
  vk::raii::Buffer stagingBuffer{nullptr};
  VmaAllocation stagingBufferMemory = nullptr;
  VmaAllocator m_allocator = nullptr;
  vk::Format m_format = vk::Format::eR8G8B8A8Srgb;
  uint32_t m_bpp = 4;
  uint32_t m_width = 0;
  uint32_t m_height = 0;
};
