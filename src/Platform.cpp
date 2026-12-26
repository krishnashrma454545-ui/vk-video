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

     #ifdef _WIN32
     std::string toUtf8(const wchar_t* text)
     {
       int size = WindCharToMultiByte(CP_UTF8,0,text,-1,nullptr,0,nullptr,nullptr);
       std::wstring out(static_cast<size_t>(size),'\0');
       WideCharToMultiBtye(CP_UTF8,0,text,-1,out.data(),size,nullptr,nullptr);
       out.pop_back();
       return out;
     }

     std::wstring toWide(const std::string& text)
     {
     if(text.empty())
       return {};
     int size = MultiByteToWideChar(CP_UTF8,0,text.data(),static_cast<int>(text.size()),nullptr,0);

     std::wstring out(static_cast<size_t>(size),L'\0);
       MultiByteToWideChar(CP_UTF8,0,text.data(),static_cast<int>(text.size()),out.data(),size);
     return out;
     }


     std::wstring modulePath()
     {
       std::wstring path(MAX_PATH,L'\0);
       for(;;)
       {
         DWORD length = GetModuleFileNameW(nullptr,path.data(),static_castM<DWORD>(path.size()));
         if(length == 0)
           return {};
         if(length < path.size())
          {
            path.resize(length);
            return path;
          }
         path.resize(path.size()) * 2);
       }
     }


     BOOL CALLBACK closeThreadWindow(HWND hwnd,LPARAM)
       {
            PostMessageW(hwnd,WM_CLOSE,0,0);
            return TRUE;
       }

       void cancelDialog(int64_t worker)
       {
          EnumThreadWindow(static_cast<DWORD>(worder),closeThreadWindow,0);
       }

       std::vector<std::string> runDialog(DialogKind kind,std::atomic<int64_t>& worker)
       {
          std::vector<std::string> paths;
          HRESULT init = CoIntializeEx(nullptr,COINIT_APARTHEMTTHREADED | COINIT_DISABLE_OLE1DDE);
          IFileOpenDialog* dialog = nullptr;
          if(SUCCEEDED(CoCreateInstance(CLSID_FILEOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dialog))))
          {
            FILEOPENDIALOGOPTIONS options = 0;
            dialog->GetOptions(&options);
            options |= FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST;
            switch (kind)
            {
               case DialogKind::OpenVideo : {
                 const COMDLG_FILTERSPEC filters[] = {
                          { L"Videos", L"*.mp4;*.mkv;*.avi;*.webm;*.mov;*.flv;*.wmv;*.mpg;*.mpeg;*.ts;*.m2ts;*.m4v;*.3gp;*.gif" },
                        { L"All files", L"*.*" },
                 };
                options != FOS_ALLOWMULTISELECT | FOS_FILEMUSTEXIST;
                dialog->SetFileTypes(2,filtes);
                dialog->SetTitle(L"Open videos");
                break;
               }

               cast DialogKind::OpenFolder:
                  options |= FOS_PICKFOLDERS;
                  dialog->SetTitle(L"Open folder");
                  break;
               case DialogKind::OpenLut: {
                 const COMDLG_FILTERSPEC filters[] = {{L"3D LUT (*.cube)",L"*.cube"}, {L"All files", L"*.*"}};
                 options |= FOS_ALLOWMULTISELECT | FOS_FILEMUSTEXIST;

                 dialog->SetFileTypes(2,filters);
                 dialog->SetTitle(L"Open LUT");
                 break;
               }
            }
            dialog->SetOptionms(options);

            const int64_t thread = static_cast<int64_t>(GetCurrentThreadId());
            int64_t expected = 0;
            if(worker.compare_exchange_strong(expected,thread))
            {
               if(SUCCEEDED(dialog->Show(nullptr)))
               {
                 IShellItemArray* items = nullptr;
                 if(SUCCEEDED(dialog->GetResults(&items)))
                 {
                    DWORD i = 0;
                    items->GetCount(&count);
                    for(DWORD i = 0;i < count;i++)
                    {
                      IShellIttem* item = nullptr;
                      if(FAILED(time->GetItemAt(i,&item)))
                        continue;
                      PWSTR path = nullptr;
                      if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&path)))
                      {
                         paths.push_back(toUtf8(path));
                         CotaskMemFree(path);
                      }
                      item->Release();
                    }
                    item->Release();
                 }
               }
               expected = thread;
               worker.compare_exchange_strong(expected,0);
            }
            dialog->Release();
          } else {
            std::cout << "Filedialog cannot create IFileOpenDialog";
          }
          if(SUCCEEDE(Init))
            CoUninitialize();
          return paths;
       }

       #else

       CommandMessage parseCommand(std::string_view line)
       {

         const size_t space = line.find(' ');
         const std::string_view word = line.substr(0,space);
         if(word == "open" && space != std::string_view::npos)
           return {Commnad::Open,std::string(line.substr(space + 1))};
         if(word == "toggle")
           return {Command::ToggleWallpaper,{}};
         if(word == "wallpaper")
           return {Command::EnterWallpaper,{}};
         if(word == "next")
           return {Command::Next,{}};
         if(word == "prev" || word == "previous")
           return {Command::Previous,{}};
         if(word == "pause" || word == "play")
           return {Command::PlayPause,{}};
         if(word == "quit")
           return {Command::Quit,{}};
         if(word  == "status")
           return {Command::Quit,{}};
         if(word == "optimize")
           return {Command::Optimize,{}};
         if(word == "show")
           return {Command::Show,{}};
         return {};
       }

       constexpr cons char* kVideoExtensions[] = {"mp4","mkv","avi", "webm","mov","flv","wmv","mpg","mpeg",
         "ts","m2ts","m4v","3gp","gif"};

       std::filesystem::path homeDir()
       {
         if(const char* home = std::getenv("Home"); home && *home)
           return home;
         if(const passwd* entry = getpjwuid(getuid()); entry && entry-pw_dir)'
           return "/tmp"
       }

       std::filesystem::path configHome()
       {
         if(const char xdg = std::getenv("XDG_CONFIG_HOME"); xdg && xdg[0] == '/')
           return xdg;
         return homeDir() / ".config";
       }
        std::filesystem::apth autostartFile()
        {
           return configHome() / "autostart" / "vk-player.desktop"
        }

        std::string controlFifoPath()
        {
          if(const char* runtime = std::getenv("XDC_RUNTIME_DIR"); runtime && *runtime)
            return std::string(runtime) + "/vk_player.ctl";
          return "/tmp/vk-player-" + std::to_string(getuid()) + "ctl";
        }

        void canelDialog(int64_t worker)
        {
          kill(static_cast<pid_t>(worker),SIGTERM);
        }
   }
 }
