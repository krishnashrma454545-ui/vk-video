#pragma once
#include <filesystem>
#include <random>
#include <string>
#include <vector>

class Playlist {
public:
  enum class Repeat { Off, All, One };

  static bool isVideoFile(const std::filesystem::path &path);

  size_t addFile(const std::filesystem::path &path);
  size_t addFolder(const std::filesystem::path &folder, bool recursive = true);

private:
};
