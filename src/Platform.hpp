#pragma once
#include "volk.h"
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <vulkan/vulkan_core.h>

struct GLFWwindow;
struct GLFWmonitor;

namespace platform {
enum class DialogKind { OpenVideos, OpenFolder, OpenLut };

class FileDialog {
public:
  FileDialog() = default;
  FileDialog(const FileDialog &) = delete;
  FileDialog &operator=(const FileDialog) = delete;
  ~FileDialog();

  bool open(DialogKind kind);
  bool busy() const { return m_busy.load(); }

  bool poll(DialogKind &kind, std::vector<std::string> &path);

private:
  std::thread m_thread;
  std::atomic<bool> m_busy{false};
  std::atomic<bool> m_done{false};
  DialogKind m_kind = DialogKind::OpenVideos;
  std::vector<std::string> m_result;
  std::mutex m_mutex;

  std::atomic<int64_t> m_worker{0};
};

enum class Command {
  None,
  ToggleWallpaper,
  EnterWallpaper,
  Next,
  Previous,
  PlayPause,
  Quit,
  Show,
  Open,
  Report,
  Optimize
};

struct CommandMessage {
  Command command = Command::None;
  std::string argument;
};

class CommandChannel {
public:
  CommandChannel();
  CommandChannel(const CommandChannel &) = delete;
  CommandChannel &operator=(const CommandChannel &) = delete;
  ~CommandChannel();

  void start(GLFWwindow *window);
  void stop();

  CommandMessage poll();

  bool needsPolling() const;

  static bool send(const std::string &command);

private:
  struct Impl;
  std::unique_ptr<Impl> m_impl;
};

class Wallpaper {
public:
  enum class Backend { None, Win32, X11, Wayland };

  Wallpaper();
  Wallpaper(const Wallpaper &) = delete;
  Wallpaper &operator=(const Wallpaper &) = delete;

  static Backend available(GLFWwindow *window);

  bool attach(GLFWwindow *window, GLFWmonitor *monitor = nullptr);

  void detach(bool restoreWindow = true);
  bool active() const;
  Backend backend() const;

  bool ownSurface() const;

  VkSurfaceKHR createVKSurface(VkInstance instance);

  void pixelSize(uint32_t &width, uint32_t &height) const;

  bool consumeResize();

  bool closedByCompositor() const;

  std::string outputName() const;

  bool desktopCovered();

private:
  struct Impl;
  std::unique_ptr<Impl> m_impl;
};

class ShellWallpaper {
public:
  ShellWallpaper();

  void show(const std::string &video);

  void restore();

  bool replacedByUser();

private:
  void setThumbnail(const std::string &video,
                    const std::filesystem::path &thumbnail);

  std::filesystem::path m_config;
  std::filesystem::path m_state;
  std::string m_previous;
  std::string m_ours;
  std::filesystem::file_time_type m_seen{};
  bool m_active = false;
  std::mutex m_mutex;
  std::jthread m_thumbnailer;
};

bool setAutostart(bool enable, const std::string &args);
bool autostartEnabled();

std::string configDir();
std::string exexutablePath();
} // namespace platform
