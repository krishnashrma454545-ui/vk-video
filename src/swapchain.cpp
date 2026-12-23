#include "swapchain.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>

vk::SurfaceFormatKHR SwapChain::chooseSurfaceFormat(
    const std::vector<vk::SurfaceFormatKHR> &formats) const {
  if (formats.empty()) {
    throw std::runtime_error("SwapChain: no surface formats available");
  }
  for (const auto &format : formats) {
    if (format.format == vk::Format::eB8G8R8A8Srgb &&
        format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear) {
      return format;
    }
  }
  return formats.front();
}

vk::PresentModeKHR SwapChain::choosePresentMode(
    const std::vector<vk::PresentModeKHR> &modes) const {
  for (const auto mode : modes) {
    if (mode == vk::PresentModeKHR::eMailbox) {
      return mode;
    }
  }
  return vk::PresentModeKHR::eFifo;
}

vk::Extent2D
SwapChain::chooseExtent(const vk::SurfaceCapabilitiesKHR &caps,
                        GLFWwindow *window) const {
  if (caps.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
    return caps.currentExtent;
  }

  int width = 0;
  int height = 0;
  glfwGetFramebufferSize(window, &width, &height);

  vk::Extent2D extent{};
  extent.width = std::clamp(static_cast<uint32_t>(width),
                            caps.minImageExtent.width,
                            caps.maxImageExtent.width);
  extent.height = std::clamp(static_cast<uint32_t>(height),
                             caps.minImageExtent.height,
                             caps.maxImageExtent.height);
  return extent;
}

void SwapChain::init(LogicalDevice &logicalDevice, GLFWwindow *window) {
  auto &physicalDevice = logicalDevice.getPhysicalDevice();
  auto &device = logicalDevice.getdevice();
  auto &surface = logicalDevice.getSurface();

  const vk::SurfaceCapabilitiesKHR caps =
      physicalDevice.getSurfaceCapabilitiesKHR(*surface);
  extent = chooseExtent(caps, window);

  const auto formats = physicalDevice.getSurfaceFormatsKHR(*surface);
  surfaceFormat = chooseSurfaceFormat(formats);

  const auto presentModes =
      physicalDevice.getSurfacePresentModesKHR(*surface);
  const vk::PresentModeKHR presentMode = choosePresentMode(presentModes);

  uint32_t minImageCount = std::max(3u, caps.minImageCount);
  if (caps.maxImageCount != 0 && minImageCount > caps.maxImageCount) {
    minImageCount = caps.maxImageCount;
  }

  vk::CompositeAlphaFlagBitsKHR compositeAlpha =
      vk::CompositeAlphaFlagBitsKHR::eOpaque;
  if (!(caps.supportedCompositeAlpha &
        vk::CompositeAlphaFlagBitsKHR::eOpaque)) {
    compositeAlpha = static_cast<vk::CompositeAlphaFlagBitsKHR>(
        static_cast<uint32_t>(vk::CompositeAlphaFlagBitsKHR::eOpaque));
    for (const auto flag : {vk::CompositeAlphaFlagBitsKHR::ePreMultiplied,
                            vk::CompositeAlphaFlagBitsKHR::ePostMultiplied,
                            vk::CompositeAlphaFlagBitsKHR::eInherit}) {
      if (caps.supportedCompositeAlpha & flag) {
        compositeAlpha = static_cast<vk::CompositeAlphaFlagBitsKHR>(
            static_cast<uint32_t>(caps.supportedCompositeAlpha));
        break;
      }
    }
  }

  vk::SwapchainCreateInfoKHR createInfo{};
  createInfo.surface = *surface;
  createInfo.minImageCount = minImageCount;
  createInfo.imageFormat = surfaceFormat.format;
  createInfo.imageColorSpace = surfaceFormat.colorSpace;
  createInfo.imageExtent = extent;
  createInfo.imageArrayLayers = 1;
  createInfo.imageUsage = vk::ImageUsageFlagBits::eColorAttachment |
                          vk::ImageUsageFlagBits::eTransferDst;
  createInfo.imageSharingMode = vk::SharingMode::eExclusive;
  createInfo.preTransform = caps.currentTransform;
  createInfo.compositeAlpha = compositeAlpha;
  createInfo.presentMode = presentMode;
  createInfo.clipped = VK_TRUE;
  createInfo.oldSwapchain = nullptr;

  swapChain = vk::raii::SwapchainKHR(device, createInfo);
  swapChainImages = swapChain.getImages();

  swapChainImageViews.clear();
  swapChainImageViews.reserve(swapChainImages.size());
  for (const auto image : swapChainImages) {
    vk::ImageViewCreateInfo viewInfo{};
    viewInfo.image = image;
    viewInfo.viewType = vk::ImageViewType::e2D;
    viewInfo.format = surfaceFormat.format;
    viewInfo.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
    swapChainImageViews.emplace_back(device, viewInfo);
  }
}

void SwapChain::cleanup() {
  swapChainImageViews.clear();
  swapChainImages.clear();
  swapChain.clear();
}

void SwapChain::recreate(LogicalDevice &logicalDevice, GLFWwindow *window) {
  logicalDevice.waitIdle();
  cleanup();
  init(logicalDevice, window);
}
