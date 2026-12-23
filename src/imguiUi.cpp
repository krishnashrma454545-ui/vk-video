#include "imguiUi.hpp"

#include "video.hpp"

#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>
#include <vulkan/vulkan_core.h>

#include <algorithm>
#include <cstdio>

#ifdef _WIN32
#include <commdlg.h>
#include <windows.h>
static std::string OpenVideoFileDialog() {
  char filename[MAX_PATH] = {};
  OPENFILENAMEA ofn = {};
  ofn.lStructSize = sizeof(ofn);
  ofn.hwndOwner = nullptr;
  ofn.lpstrFilter = "Video Files\0*.mp4;*.mkv;*.avi;*.webm;*.mov;*.flv;*.wmv;*."
                    "mpg;*.mpeg;*.ts;*.m4v;*.3gp\0All Files\0*.*\0";
  ofn.lpstrFile = filename;
  ofn.nMaxFile = MAX_PATH;
  ofn.lpstrTitle = "Open Video";
  ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
  if (GetOpenFileNameA(&ofn)) {
    return std::string(filename);
  }
  return {};
}
#else
static std::string OpenVideoFileDialog() {
  FILE *pipe = popen(
      "zenity --file-selection --title='Open Video' --file-filter='Video files | "
      "*.mp4 *.mkv *.avi *.webm *.mov *.flv *.wmv *.mpg *.mpeg *.ts *.m4v "
      "*.3gp' 2>/dev/null",
      "r");
  if (pipe == nullptr) {
    return {};
  }
  char buffer[4096] = {};
  std::string path;
  if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
    path = buffer;
    if (!path.empty() && path.back() == '\n') {
      path.pop_back();
    }
  }
  pclose(pipe);
  return path;
}
#endif

void imguiRender::init(LogicalDevice &logicalDevice,
                       vk::raii::DescriptorPool &imguiPool,
                       uint32_t swapchainImageCount, vk::Format swapchainFormat,
                       GLFWwindow *window) {
  auto &device = logicalDevice.getdevice();

  vk::DescriptorPoolSize poolSize{};
  poolSize.type = vk::DescriptorType::eCombinedImageSampler;
  poolSize.descriptorCount = 100;

  vk::DescriptorPoolCreateInfo poolInfo{};
  poolInfo.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;
  poolInfo.maxSets = 100;
  poolInfo.poolSizeCount = 1;
  poolInfo.pPoolSizes = &poolSize;
  imguiPool = vk::raii::DescriptorPool(device, poolInfo);

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGui::StyleColorsDark();

  ImGui_ImplGlfw_InitForVulkan(window, true);

  VkPipelineRenderingCreateInfo renderingInfo{};
  renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
  renderingInfo.colorAttachmentCount = 1;
  renderingInfo.pColorAttachmentFormats =
      reinterpret_cast<const VkFormat *>(&swapchainFormat);

  ImGui_ImplVulkan_InitInfo initInfo{};
  initInfo.ApiVersion = VK_API_VERSION_1_3;
  initInfo.Instance = *logicalDevice.getInstance();
  initInfo.PhysicalDevice = *logicalDevice.getPhysicalDevice();
  initInfo.Device = *device;
  initInfo.QueueFamily = logicalDevice.getQueueIndex();
  initInfo.Queue = *logicalDevice.GetQueue();
  initInfo.DescriptorPool = *imguiPool;
  initInfo.MinImageCount = std::max(2u, swapchainImageCount);
  initInfo.ImageCount = swapchainImageCount;
  initInfo.UseDynamicRendering = true;
  initInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
  initInfo.PipelineInfoMain.PipelineRenderingCreateInfo = renderingInfo;

  ImGui_ImplVulkan_Init(&initInfo);
  m_initialized = true;
}

void imguiRender::RenderImgui(
    const vk::raii::CommandBuffer &commandBuffer, float width, float height,
    videoply &videoPlayer) {
  ImGui_ImplVulkan_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();

  const float controlsHeight = 90.0f;
  ImGui::SetNextWindowPos(ImVec2(0.0f, std::max(0.0f, height - controlsHeight)));
  ImGui::SetNextWindowSize(ImVec2(width, controlsHeight));
  ImGui::SetNextWindowBgAlpha(0.75f);
  ImGui::Begin("##controls", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                   ImGuiWindowFlags_NoScrollWithMouse |
                   ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoFocusOnAppearing);

  if (ImGui::Button(videoPlayer.isPlaying() ? "Pause" : "Play")) {
    videoPlayer.playpause();
  }
  ImGui::SameLine();
  if (ImGui::Button("<< 5s")) {
    videoPlayer.backward5Seconds();
  }
  ImGui::SameLine();
  if (ImGui::Button(">> 5s")) {
    videoPlayer.forward5Seconds();
  }
  ImGui::SameLine();
  if (ImGui::Button("Open")) {
    const std::string path = OpenVideoFileDialog();
    if (!path.empty()) {
      m_fileRequested = true;
      m_requestedPath = path;
    }
  }

  const float total = static_cast<float>(videoPlayer.getTotalDuration());
  if (total > 0.0f) {
    float current = static_cast<float>(videoPlayer.getProgressBar());
    if (ImGui::SliderFloat("##seek", &current, 0.0f, total, "%.1f s")) {
      videoPlayer.setProgressBar(current);
    }
  } else {
    ImGui::TextUnformatted("No video loaded");
  }

  ImGui::End();

  ImGui::Render();
  ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), *commandBuffer);
}

void imguiRender::cleanupImgui() {
  if (!m_initialized) {
    return;
  }
  ImGui_ImplVulkan_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
  m_initialized = false;
}
