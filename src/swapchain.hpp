#pragma once
#include "logicalDevice.hpp"
#include <vector>

class SwapChain {
public:
  SwapChain() = default;
  ~SwapChain() = default;

  void init(LogicalDevice &logicalDevice, GLFWwindow *window);
  void recreate(LogicalDevice &logicalDevice, GLFWwindow *window);
  void cleanup();

  vk::raii::SwapchainKHR &getSwapChain() { return swapChain; }
  const std::vector<vk::Image> &getImage() const { return swapChainImages; }
  const std::vector<vk::raii::ImageView> &getImageView() const {
    return swapChainImageViews;
  }
  vk::SurfaceFormatKHR getSurfaceFormat() const { return surfaceFormat; }
  vk::Extent2D getExtent() const { return extent; }
  uint32_t getImageCount() const {
    return static_cast<uint32_t>(swapChainImages.size());
  }

private:
  vk::SurfaceFormatKHR chooseSurfaceFormat(
      const std::vector<vk::SurfaceFormatKHR> &formats) const;
  vk::PresentModeKHR choosePresentMode(
      const std::vector<vk::PresentModeKHR> &modes) const;
  vk::Extent2D chooseExtent(const vk::SurfaceCapabilitiesKHR &caps,
                            GLFWwindow *window) const;

  vk::raii::SwapchainKHR swapChain{nullptr};
  std::vector<vk::Image> swapChainImages;
  std::vector<vk::raii::ImageView> swapChainImageViews;
  vk::SurfaceFormatKHR surfaceFormat{};
  vk::Extent2D extent{};
};
