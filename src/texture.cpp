#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "texture.hpp"

#include "commandPool.hpp"

#include <cstring>
#include <stdexcept>

vktexture::~vktexture() {
  imageView.clear();
  sampler.clear();

  if (m_allocator != nullptr) {
    if (*stagingBuffer != nullptr) {
      const auto rawBuffer = *stagingBuffer;
      stagingBuffer.release();
      vmaDestroyBuffer(m_allocator, rawBuffer, stagingBufferMemory);
    }
    if (*textureImage != nullptr) {
      const auto rawImage = *textureImage;
      textureImage.release();
      vmaDestroyImage(m_allocator, rawImage, textureImageMemoryAlloc);
    }
  }
}

void vktexture::CreateTextureForVideo(LogicalDevice &logicalDevice,
                                      CommandPool &commandPool, uint32_t width,
                                      uint32_t height, vk::Format format) {
  m_allocator = logicalDevice.GetAllocator();
  auto &device = logicalDevice.getdevice();
  m_format = format;
  m_bpp = bytesPerPixelForFormat(format);
  m_width = width;
  m_height = height;

  vk::ImageCreateInfo imageInfo{};
  imageInfo.imageType = vk::ImageType::e2D;
  imageInfo.format = format;
  imageInfo.extent = vk::Extent3D{width, height, 1};
  imageInfo.mipLevels = 1;
  imageInfo.arrayLayers = 1;
  imageInfo.samples = vk::SampleCountFlagBits::e1;
  imageInfo.tiling = vk::ImageTiling::eOptimal;
  imageInfo.usage = vk::ImageUsageFlagBits::eTransferDst |
                    vk::ImageUsageFlagBits::eTransferSrc |
                    vk::ImageUsageFlagBits::eSampled;
  imageInfo.sharingMode = vk::SharingMode::eExclusive;
  imageInfo.initialLayout = vk::ImageLayout::eUndefined;

  VkImageCreateInfo rawImageInfo = imageInfo;
  VmaAllocationCreateInfo imageAllocInfo{};
  imageAllocInfo.usage = VMA_MEMORY_USAGE_GPU_ONLY;

  VkImage rawImage = VK_NULL_HANDLE;
  if (vmaCreateImage(m_allocator, &rawImageInfo, &imageAllocInfo, &rawImage,
                     &textureImageMemoryAlloc, nullptr) != VK_SUCCESS) {
    throw std::runtime_error("vktexture: failed to create image via VMA");
  }
  textureImage = vk::raii::Image(device, rawImage);

  vk::ImageViewCreateInfo viewInfo{};
  viewInfo.image = *textureImage;
  viewInfo.viewType = vk::ImageViewType::e2D;
  viewInfo.format = format;
  viewInfo.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
  viewInfo.subresourceRange.baseMipLevel = 0;
  viewInfo.subresourceRange.levelCount = 1;
  viewInfo.subresourceRange.baseArrayLayer = 0;
  viewInfo.subresourceRange.layerCount = 1;
  imageView = vk::raii::ImageView(device, viewInfo);

  vk::SamplerCreateInfo samplerInfo{};
  samplerInfo.magFilter = vk::Filter::eLinear;
  samplerInfo.minFilter = vk::Filter::eLinear;
  samplerInfo.mipmapMode = vk::SamplerMipmapMode::eLinear;
  samplerInfo.addressModeU = vk::SamplerAddressMode::eClampToEdge;
  samplerInfo.addressModeV = vk::SamplerAddressMode::eClampToEdge;
  samplerInfo.addressModeW = vk::SamplerAddressMode::eClampToEdge;
  samplerInfo.maxLod = 0.0f;
  sampler = vk::raii::Sampler(device, samplerInfo);

  const vk::DeviceSize imageSize =
      static_cast<vk::DeviceSize>(width) * height * m_bpp;

  VkBufferCreateInfo bufferInfo{};
  bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  bufferInfo.size = imageSize;
  bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
  bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

  VmaAllocationCreateInfo bufferAllocInfo{};
  bufferAllocInfo.usage = VMA_MEMORY_USAGE_CPU_ONLY;

  VkBuffer rawStaging = VK_NULL_HANDLE;
  if (vmaCreateBuffer(m_allocator, &bufferInfo, &bufferAllocInfo, &rawStaging,
                      &stagingBufferMemory, nullptr) != VK_SUCCESS) {
    throw std::runtime_error(
        "vktexture: failed to create staging buffer via VMA");
  }
  stagingBuffer = vk::raii::Buffer(device, rawStaging);

  commandPool.transitionImageLayout(textureImage, vk::ImageLayout::eUndefined,
                                    vk::ImageLayout::eShaderReadOnlyOptimal,
                                    logicalDevice);
}

void vktexture::updateTexture(const uint8_t *pixels, uint32_t width,
                              uint32_t height, LogicalDevice &logicalDevice,
                              CommandPool &commandPool) {
  if (width != m_width || height != m_height) {
    throw std::runtime_error(
        "vktexture::updateTexture: size does not match allocated texture");
  }

  const vk::DeviceSize imageSize =
      static_cast<vk::DeviceSize>(width) * height * m_bpp;

  void *data = nullptr;
  vmaMapMemory(m_allocator, stagingBufferMemory, &data);
  std::memcpy(data, pixels, static_cast<size_t>(imageSize));
  vmaUnmapMemory(m_allocator, stagingBufferMemory);

  commandPool.transitionImageLayout(
      textureImage, vk::ImageLayout::eShaderReadOnlyOptimal,
      vk::ImageLayout::eTransferDstOptimal, logicalDevice);
  commandPool.copyBufferToImage(stagingBuffer, textureImage, width, height,
                                logicalDevice);
  commandPool.transitionImageLayout(
      textureImage, vk::ImageLayout::eTransferDstOptimal,
      vk::ImageLayout::eShaderReadOnlyOptimal, logicalDevice);
}
