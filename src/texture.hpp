#pragma once
#include "logicalDevice.hpp"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

class vktexture {
public:
  vktexture();
  ~vktexture();

  void CreateTexturevk(UBObuffer &buffer, LogicalDevice &logicaldev,
                       CommandPool &commandpool, uint32_t width,
                       uint32_t height);
  void CreateTextureForVideo(UBOBuffer &Ubobuffer, LogicalDevice &logicaldev,
                             CommandPool &commandPool, uint32_t width,
                             uint32_t height,
                             vk::Format format = vk::Format::eR8G8B8A8Srgb);
  void updateTexture(const uint8_t *pixels, uint32_t width, uint32_t height,
                     LogicalDevice &logicaldev, CommandPool &commandPool);
  void CreateImage(uint32_t width, uint32_t height, vk::Format format,
                   vk::ImageUsageFlags usage, VmaMemoryUsage memUsage,
                   vk::ImageTiling tiling, vk::raii::Image &image,
                   VmaAllocation &imageMemory, LogicalDevice &logicalDev);
  const vk::raii::Image &getTextureImage() const { return textureImage; }
  const vk::raii::DeviceMemory &getTextureImageMemory() const {
    return textureImageMemory;
  }
  void setAllocator(VmaAllocator allocator) { m_allocator = allocator; }
  void createTextureImage();
  void createTextureImageView();
};
