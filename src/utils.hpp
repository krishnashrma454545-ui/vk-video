#pragma once
#include <fstream>
#include <stdexcept>
#include <vector>

#ifndef VK_VIDEO_SHADER_DIR
#define VK_VIDEO_SHADER_DIR "shader"
#endif

inline std::string shaderPath(const std::string &name) {
  return std::string(VK_VIDEO_SHADER_DIR) + "/" + name;
}

static std::vector<char> readFile(const std::string &filename) {
  std::ifstream file(filename, std::ios::ate | std::ios::binary);

  if (!file.is_open()) {
    throw std::runtime_error("failed to open file!");
  }

  std::vector<char> buffer(file.tellg());
  file.seekg(0, std::ios::beg);
  file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
  file.close();
  return buffer;
}
