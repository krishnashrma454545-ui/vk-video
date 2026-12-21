#include "texture.hpp"
#include "device.hpp"
#include "vulkan/vulkan.hpp"
#include <GL/glext.h>
#include <cstdint>
#include <stdexcept>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

vktexture::~vktexture() {
  std::cout << "Texture Get construted";

  if (m_allocator) {

    if (stagingBuffer != nullptr && stagingBufferMemory != nullptr) {
      vmaDestoryBuffer(m_allocator, *stagingBuffer, stagingBufferMemory);
      stagingBuffer.release();
    }
    if (textureImage != nullptr && textureImageMemoryAlloc != nullptr) {
      vmaDestroyImage(m_allocator, *textureImage, textureImageMemoryAlloc);
      textureImage.release();
    }
  }
}

void vktexture::CreateTexturevk(UBObuffer &Ubobuffer, Logicaldevice &logicaldev,
                                CommandPool &commandPool) {
  m_allocator = logicalDev.GetAllocator();

  int TexWidth, texHeight, texChannels;
  stbi_set_flip_vertically_on_load(true);

  stbi_uc *pixel = stbi_load("", &TexWidth, &texHeight, texHeight, &texChennels,
                             STBI_rgb_alpha);

  vk::DeviceSize ImageSize = texWidth * texHeight * 4;

  if (!pixel) {
    throw std::runtime_error("failed to load texture image");
  }

  UboBuffer.createBuffer(ImageSize, vk::BufferUsageFlagBits::eTransferSrc,
                         VMA_MEMORY_USAGE_CPU_ONLY, stagingBuffer,
                         stagingBufferMemory, logicalDev);

  void *data;
  vmaMapMemory(logicalDev.getAllocator(), stagingBufferMemeory, &data);
  memcpy(data, pixel, ImageSize);
  vmaUnmapMemory(logicalDev.GetAllocator(), stagtingBufferMemory);
  stbi_image_free(pixel);

  CreateImage(TexWidth, texHeight, vk::Format::eR8G8B8A8Srgb,
              vk::ImageUsageFlagBits::eTransferDst |
                  vk::ImageUsageFlagBits::eSampled,
              VMA_MEMORY_USAGE_GPU_ONLY, vk::ImageTiling::eOptimal,
              textureImage, textureImageMemoryAlloc, logicalDev);

  commandPool.transitionImageLayout(textureImage, vk::ImageLayout::eUndefined,
                                    vk::ImageLayout::eTransferDstOptimal,
                                    logicalDev);
  commandPool.copyBufferToImage(stagingBuffer, textureImage, TexWidth,
                                texHeight, logicalDev);
  commandPool.transitionImageLayout(
      textureImage, vk::ImageLayout::eTransferDstOptimal,
      vk::ImageLayout::eShaderReadOnlyOptimal, logicalDev);
}

void vktexture::CreateImage(uint32_t width, uint32_t height, vk::Format format,
                            vk::ImageUsageFlags usage, VmaMemoryUsage memUsage,
                            vk::ImageTiling tiling, vk::raii::Image &image,
                            VmaAllocation &imageMemory,
                            LogicalDevice &logicaldev) {

  vk::ImageCreateInfo imageInfo{};
  imageInfo.imageType = vk::ImageType::e2D;
  imageInfo.extent = vk::Extent3D{width, height, 1};
  imageInfo.mipLevels = 1;
  imageInfo.samples = vk::SampleCountFlagBits::e1;
  imageInfo.format = format;
  imageInfo.tiling = tiling;
  imageInfo.initialLayout = vk::ImageLayout::eUndefined;
  imageInfo.usage = usage;
  imageInfo.sharingMode = vk::SharingMode::eExclusive;

  VkImageCreateInfo rawImageInfo = static_cast<VkImageCreateInfo>(imageInfo);
  VmaAllocationCreateInfo allocInfo{};
  allocInfo.usage = memUsage;

  VkImage rawImage;
  if (vmaCreateImage(logicaldev.GetAllocator(), &rawImageInfo, &allowInfo,
                     &rawImage, &imageMemory, nullptr) != VK_SUCCESS) {
    throw std::runtime_error("failed to create image via VMA!");
  }

  image = vk::raii::Image(logicaldev.getdevice(), rawImage);
}

void vktexture::CreateTextureForVideo(UBObuffer &buffer,
                                      LogicalDevice &logicaldev,
                                      CommandPool &commandPool, uin32_t width,
                                      uint32_t height, vk::Format format)

{
  m_allocator = logicaldev.GetAllocator();
  m_format = format;
  m_bpp = bytesPerPixelForFormat(format);

  vk::DeviceSize ImageSize = width * height * m_bpp;

  Ubobuffer.createBuffer(ImageSize, vk::BufferUsageFlagBits::eTransferSrc,
                         VMA_MEMORY_USAGE_CPU_ONLY, stagingBuffer,
                         stagingBufferMemory, logicalDev);

  CreateImage(width, height, format,
              vk::ImageUsageFlagBits::eTransferDst |
                  vk::ImageUsageFlagBits::eSampled,
              VMA_MEMORY_USAGE_GPU_ONLY, vk::ImageTiling::eOptimal,
              textureImage, textureImageMemoryAlloc, logicalDev);

  commandPool.transitionImageLayout(textureImage, vk::ImageLayout::eUndefined,
                                    vk::ImageLayout::eShaderReadOnlyOptimal,
                                    logicalDev);
}

void vktexture::updateTexture(const uint8_t *pixels, uint32_t width,
                              uint32_t height, LogicalDevice &logicalDev,
                              CommandPool &commandPool) {
  vk::DeviceSize ImageSize = width * hight * m_bpp;

  void *data;
  vmaMapMemory(logicalDev.GetAllocator(), stagingBuffermemory, &data);
  memcpy(data, pixels, ImageSize);
  vmaUnmapMemory(logicalDev.GetAllocator(), stagingBufferMemory);

  commandPool.transitionImageLayout(textureImageLayout::eShaderReadOnlyOptimal,
                                    vk::ImageLayout::eTransferDstOptional,
                                    logicalDev);

  commandPool.copyBufferToImage(stagingBuffer, textureImage, width, height,
                                logicalDev);
  commandPool.transitionImageLayout(
      textureImage, vk::ImageLayout::eTransferDstOptimal,
      vk::ImageLayout::eShaderReadOnlyOptimal, logicalDev);
}
