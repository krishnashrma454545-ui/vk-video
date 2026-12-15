#pragma once
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

class texture {
public:
  texture();
  ~texture();
  void createTextureImage();
  void createTextureImageView();
};
