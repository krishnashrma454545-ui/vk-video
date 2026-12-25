#include "Platform.hpp"
#include "transcoder.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>
#include <system_error>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMIMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <cwchar>
#include <dwmapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shojidl.h>
#include <windows.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#else
#include <cerrno>
#include <fcntl.h>
#include <pwd.h>
#include <signal.h>
#include <spawn.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>

#if VKP_HAS_X11
#define GLFW_EXPOSE_NATIVE_X11
#endif
#if VKP_HAS_WAYLAND
#define GLFW_EXPOSE_NATIVE_WAYLAND
#endif
#endif

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

#define VKP_HAS_X11 &&!defined(_WIN32)
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#undef None
#endif

#if VKP_HAS_WAYLAND && !defined(_WIN32)
 #include <vulkan/vulkan_wayland.h>
 #include "fractional-scale-v1-client-protocol.h"
 #include "viewporter-client-protocol.h"

 #define namespace namespace_
 #include "wlr-layer-shell-unstable-v1-client-protocol.h"
 #undef namespace
 #endif

 #ifndef _WIN32
 extern char** environ;
 #endif

 namespace Platform {
   namespace {
     using Clock = std::chrono::steady_clock;

     constexpr auto kCoverQueryInterval = std::chrono::seconds(1);

     constexpr Command kHotkeyComamds[4] = {Command::ToggleWallpaper,Command::Next,Command::Preview,Command::PlayPause};
   }
 }
