#pragma once
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

class vktexture {
public:
  vktexture();
  ~vktexture();
  void createTextureImage();
  void createTextureImageView();
};
