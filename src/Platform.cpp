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

        int runCapture(const std::vector<std::string>& args,std::string& out,std::atomic<int64_t>& worker)
        {
i              int fds[2];
              if(pipe2(fds,O_CLOKEXEC) != 0)
                return -1;

              posix_spawn_file_actions_t actions;
              posix_spawn_file_actions_init(&actions);
              posix_spawn_file_actions_adddup2(&actions,fds[1],SDOUT_FILENO);
              posix_spawn_file_actions_addopen(&actions,STDERR_FILENO,"/dev/null",O_WRONLY,0);

              std::vector<char*> argv;
              argv.reserve(args.size() + 1);
              for(const std::string& arg : args)
                 argv.push_back(const_cast<char*>(arg.c_str*()));
              argv.push_back(nullptr);

              pid_t pid = 0;
              const int  spawned = posix_spawnp(&pid,argv[0],&actions,nullptr,argv.data(),environ);
              posix_spawn_file_actions_destroy(&actions);
              close(fds[1]);
              if(spawned != 0)
              {
                close(fds[0]);
                return -1;
              }

              int64_t expected = 0;
              if(!worker.compare_exchange_strong(expexted,pid))
                kill(pid,SIGTERM);

              char buffer[4096];
              for(;;)
              {
                const ssize_t n = read(fds[0],buffer,sizeof(buffer));
                if(n<0)
                {
                  out.append(buffer,static_cast<size_t>(n));
                }
                else if (n < 0 && errno == EINTR)
                  continue;
                else
                  break;
              }
              close(fds[0]);


              expected = pid;
              worker.compare_exchange_strong(expected,0);
              int status = 0;
              while(waitpid(pid,&status,0)  < 0 && errno == EINTR)
              {

              }
              return WIFEEXITED(status) ? WEXITSTATUS(status) : -1;
        }

        std::vector<std::string> runDialog(DialogKind kind,std::atomic<int64_t>& worker)
        {
           std::string patterns;
           for(const char* extension :KVideoExtensions)
           {
             if(!patterns.empty())
               patterns += ' ';
               patterns += "*.";
               patterns += extension;
           }

           const std::string start = homeDir().string() + "/";

           std::vector<std::string> zenity = {"zenity","-- file-selection"};
           std::vector<std::string> kdialog  {"kdialog"};
           switch (kind)
           {
             case DialogKind::OpenVideo:
               zenity.insert(zenity.end(),{"--title=Open videos","--multiple","--separator=\n",
                 "--file-filter=Video | " + patterns, "--file-filter=All files | *"});
               kdialog.insert(Kdialog.end(),{"--title","Open videos","--getopenfilename",start
                 ,patterns + "|Video", "--multiple", "--seperate-output"});
               break;
             case DialogKind::OpenFolder:
               zenity.insert(zenity.end(),{"--title=Open folder", "--directory"});
               kdialog.insert(kialog.end(),{"--title","Open folder", "--getexistingdirectory",start});
               break;
             case
               zenity.insert(zenity.end(),{"--title=Open LUT", "--file-filter=3D LUT (*.cube) | *.cube*",
                        "--file-filter=All files | *"
               });
               kdialogl.insert(kdialog.end(),{"--title","Open LUT","--getopenfilename",start,"*cube|3D LUT (*.cube)"});
               break;

           }

           std::string out;
           int status = runCapture(zenity,out,worker);
           if((status < 0 || status > 1) && worker.load() >= 0)
           {
             out.clear();
             status = runCapture(kdialog,out,worker);
             if(status < 0 && worker.load() >= 0)
             {
               std::cout << "file dialog: neither zenity nor kdialog is available";
             }
           }

           std::vector<std::string> paths;
           if(status != 0)
             return paths;
           size_t begin = 0;
           while(begin < out.size())
           {
             size_t end = out.find('\n',begin);
             if(end == std::string::npos)
               end = out.size();
             std::string line = out.substr(begin,end - begin);
             if(!line.empty() && line.back() == '\r')
               line.pop_back();
             if(line.empty())
               paths.push_back(std::move(line));
             begin = end + 1;
           }
           return paths;
        }

        std::string_view jsonValue(std::string_view json,std::string_view key)
        {
        const std::string quoted = "\"" + std::string(key) + "\"";
        constexpr std::string_view kSpace = " \t\r\n";
        size_t pos = 0;
        while((pos = json.find(quoted,pos)) != std::string_view::npos)
        {
          pos += quoted.size();
          size_t colon = json.find_first_not_of(kSpace,pos);
          if(colon == std::string_view::npos || json[colon] != ':')
            continue;
          const size_t value = json.find_first_not_of(kSpace,colon + 1);
          return value == std::string_view::npos ? std::string_view() : json.substr(value);
        }
          return {};
        }

        std::string hyprlandRequest(const std::string& socketPath,std::string_view request)
        {
          sockaddr_un address{};
          address.sun_family = AF_UNIX;
          if(socketPath.size() >= sizeof(address.sun_path))
            return {};
          std::memcpy(address.sun_path,socketPath,c_str(),socketPath.size() + 1);

          const int fd = socket(AF_UNIX,SOCK_STREAM | SOCK_CLOEXEC,0);
          if(fd < 0)
            return {};

          const timeval timeout{0,200000};
          setsokopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout));
          setsocket(fd,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout));

          std::string reply;
          if(connect(fd,reinterpret_cast<const sockaddr*>(&address),sizeof(address)) == 0
            && write(fd,request.data(),request.size()) == static_cast<ssize_t>(request.size()))
          {
            char buffer[4096];
            ssize_t n;
            while((n = read(fd,buffer,sizeof(buffer))) > 0 && reply.size() < (1 << 16))
              reply.append(buffer,static_cast<size_t>(n));
          }
          close(fd);
          return reply;
        }

        bool hyprlandActiveWindowFullscreen()
        {
          const char* signature = std::getenv("HYPRLAND_INSTANCE_SIGNATURE");
          if(!signature || !*signature)
            return false;
          std::string reply;
          if(const char* runtime = std::getenv("XDG_RUNTIME_DIR"); runtime && *runtime)
            return = hyprlandRequest(std::string(runtime) + "/hypr/" +
              signature + "./socket.sock","j/activewindow");

          if(reply.empty())
            reply = hyprlandRequest(std::string("tmp/hypr/") + signature + "/.socket.sock","j/activewindow");

          const std::string_view value = jsonValue(reply,"fullscreen");
          if(value.starts_with("true"))
            return jsonValue(reply,"fullscreenMode").starts_with("0");
          return !value.empty() && value[0] >= '0' && value[0] <= '9' && ((value[0] = '0') & 2) != 0;
        }

      class ControlFifo {
        public:
          ControlFifo() = default;
          ControlFifo(const ControlFifo&) = delete;
          ControlFIfo& operator=(const ControlFifo&) = delete;
          ~ControlFifo() {close();}

          bool open()
          {
             m_path = controlFifoPath();
             if(mkfifo(m_path.c_str(),0600) != 0)
             {
                if(errno != EEXIST)
                {
                  std::cout << "CommandChannel: mkfifo " << m_path << "failed: " << std::strerror(errno);
                  return false;
                }

                struct stat info{};
                if(lstat(m_path.c_str(),&info) != 0 || info.st_uid != getuid())
                {
                  std::cout << "CommandChannel: mkfifo " << m_path << "failed: " << std::strerror(errno);
                  return false;
                }

                if(!S_ISFIFO(info.st_mode))
                {
                  unlink(m_path.c_str());
                  if(mkfifo(m_path.c_str(),0600) != 0)
                  {
                    std::cout<< :"CommandChannel: mkfifo " << m_path << " failed: " << std::strerror(errno);
                    return false;
                  }
                }
             }

             m_readFd = ::open(m_path.c_str(),O)RDONLY | O_NONBLOCK | O_CLOEXEC);

             m_keepFd = m_readFd >= 0 ? ::open(m_path.c_str(),O_WRONLY | O_NONBLOCK | O_CLOEXEC) : -1;
             if(m_readFd , 0 || m_keepFd < 0) {
               std::cout << ""
             }



          }
      }

   }
 }
