file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
  "*.cpp"
  "*.c"
  "*.hpp"
  "*.h"
)

add_executable(app ${SOURCES})

target_compile_definitions(app PRIVATE VULKAN_HPP_NO_STRUCT_CONSTRUCTORS)
target_link_libraries(app PRIVATE
  Vulkan::Vulkan
  glfw
  glm::glm
  imgui
  PkgConfig::FFMPEG
)
