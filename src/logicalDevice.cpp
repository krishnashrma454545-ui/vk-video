#include "logicalDevice.hpp"

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <string>

LogicalDevice::~LogicalDevice() {
  if (m_allocator != nullptr) {
    vmaDestroyAllocator(m_allocator);
    m_allocator = nullptr;
  }
}

void LogicalDevice::waitIdle() {
  if (device != nullptr) {
    device.waitIdle();
  }
}

void LogicalDevice::init(GLFWwindow *window) {
  if (window == nullptr) {
    throw std::runtime_error("LogicalDevice::init: null GLFW window");
  }

  uint32_t extensionCount = 0;
  const char *const *glfwExtensions =
      glfwGetRequiredInstanceExtensions(&extensionCount);
  if (glfwExtensions == nullptr || extensionCount == 0) {
    throw std::runtime_error(
        "LogicalDevice::init: GLFW did not provide instance extensions");
  }

  std::vector<const char *> extensions(glfwExtensions,
                                       glfwExtensions + extensionCount);

  vk::ApplicationInfo appInfo{};
  appInfo.pApplicationName = "vk-video";
  appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
  appInfo.pEngineName = "video-engine";
  appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
  appInfo.apiVersion = vk::ApiVersion13;

  vk::InstanceCreateInfo instanceInfo{};
  instanceInfo.pApplicationInfo = &appInfo;
  instanceInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
  instanceInfo.ppEnabledExtensionNames = extensions.data();

  instance = vk::raii::Instance(context, instanceInfo);

  VkSurfaceKHR rawSurface = VK_NULL_HANDLE;
  if (glfwCreateWindowSurface(*instance, window, nullptr, &rawSurface) !=
      VK_SUCCESS) {
    throw std::runtime_error("LogicalDevice::init: failed to create surface");
  }
  surface = vk::raii::SurfaceKHR(instance, rawSurface);

  std::vector<vk::raii::PhysicalDevice> physicalDevices =
      instance.enumeratePhysicalDevices();

  const vk::PhysicalDeviceVulkan13Features known13{};
  size_t selectedIndex = physicalDevices.size();

  for (size_t i = 0; i < physicalDevices.size(); ++i) {
    auto &candidate = physicalDevices[i];

    const auto properties = candidate.getProperties();
    if (properties.apiVersion < vk::ApiVersion13) {
      continue;
    }

    const auto queueFamilies = candidate.getQueueFamilyProperties();
    uint32_t graphicsQueue = ~0u;
    for (uint32_t q = 0; q < queueFamilies.size(); ++q) {
      if ((queueFamilies[q].queueFlags & vk::QueueFlagBits::eGraphics) &&
          candidate.getSurfaceSupportKHR(q, *surface)) {
        graphicsQueue = q;
        break;
      }
    }
    if (graphicsQueue == ~0u) {
      continue;
    }

    const auto availableExtensions =
        candidate.enumerateDeviceExtensionProperties();
    const bool hasSwapchain =
        std::any_of(availableExtensions.begin(), availableExtensions.end(),
                    [](const vk::ExtensionProperties &ext) {
                      return std::strcmp(ext.extensionName,
                                         vk::KHRSwapchainExtensionName) == 0;
                    });
    if (!hasSwapchain) {
      continue;
    }

    auto features =
        candidate.getFeatures2<vk::PhysicalDeviceFeatures2,
                               vk::PhysicalDeviceVulkan13Features>();
    const auto &features13 =
        features.get<vk::PhysicalDeviceVulkan13Features>();
    if (!features13.dynamicRendering || !features13.synchronization2) {
      continue;
    }

    queueIndex = graphicsQueue;
    selectedIndex = i;
    break;
  }

  if (selectedIndex == physicalDevices.size()) {
    throw std::runtime_error(
        "LogicalDevice::init: failed to find a suitable Vulkan 1.3 GPU");
  }

  physicalDevice = std::move(physicalDevices[selectedIndex]);

  vk::PhysicalDeviceVulkan13Features features13{};
  features13.dynamicRendering = VK_TRUE;
  features13.synchronization2 = VK_TRUE;

  vk::PhysicalDeviceFeatures2 features2{};
  features2.pNext = &features13;

  const float queuePriority = 1.0f;
  vk::DeviceQueueCreateInfo queueInfo{};
  queueInfo.queueFamilyIndex = queueIndex;
  queueInfo.queueCount = 1;
  queueInfo.pQueuePriorities = &queuePriority;

  const std::vector<const char *> deviceExtensions = {
      vk::KHRSwapchainExtensionName};

  vk::DeviceCreateInfo deviceInfo{};
  deviceInfo.pNext = &features2;
  deviceInfo.queueCreateInfoCount = 1;
  deviceInfo.pQueueCreateInfos = &queueInfo;
  deviceInfo.enabledExtensionCount =
      static_cast<uint32_t>(deviceExtensions.size());
  deviceInfo.ppEnabledExtensionNames = deviceExtensions.data();

  device = vk::raii::Device(physicalDevice, deviceInfo);
  m_graphicQueue = vk::raii::Queue(device, queueIndex, 0);

  VmaVulkanFunctions vulkanFunctions{};
  vulkanFunctions.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
  vulkanFunctions.vkGetDeviceProcAddr = vkGetDeviceProcAddr;

  VmaAllocatorCreateInfo allocatorInfo{};
  allocatorInfo.physicalDevice = *physicalDevice;
  allocatorInfo.device = *device;
  allocatorInfo.instance = *instance;
  allocatorInfo.pVulkanFunctions = &vulkanFunctions;
  allocatorInfo.vulkanApiVersion = VK_API_VERSION_1_3;

  if (vmaCreateAllocator(&allocatorInfo, &m_allocator) != VK_SUCCESS) {
    throw std::runtime_error(
        "LogicalDevice::init: failed to create VMA allocator");
  }
}
