cmake_minimum_required(VERSION 4.5)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  message(FATAL_ERROR
    "Configure the project from the repository root instead:\n"
    "  cmake -S . -B build")
endif()

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
  "*.cpp"
)

# Never pick up generated build artifacts (e.g. a stray src/build directory).
list(FILTER SOURCES EXCLUDE REGEX "/build/")

# device.cpp and physicaldevice.cpp are the old, unused implementation that was
# replaced by LogicalDevice / SwapChain. Keep them in the tree, but do not try
# to build the stale code.
list(REMOVE_ITEM SOURCES
  ${CMAKE_CURRENT_SOURCE_DIR}/device.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/physicaldevice.cpp
)

add_executable(app ${SOURCES})

target_include_directories(app PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/vendor/utils
  ${CMAKE_SOURCE_DIR}/vendor/imgui
  ${CMAKE_SOURCE_DIR}/vendor/imgui/backends
)

target_compile_definitions(app PRIVATE VULKAN_HPP_NO_STRUCT_CONSTRUCTORS)
target_link_libraries(app PRIVATE
  Vulkan::Vulkan
  glfw
  glm::glm
  imgui
  PkgConfig::FFMPEG
)

find_program(SLANGC_EXECUTABLE NAMES slangc
  HINTS /opt/shader-slang-bin/bin /usr/local/bin
)
if(SLANGC_EXECUTABLE)
  set(SHADER_SOURCE ${CMAKE_SOURCE_DIR}/basic.slang)
  set(SHADER_OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/shader/basic.spv)
  add_custom_command(
    OUTPUT ${SHADER_OUTPUT}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/shader
    COMMAND ${SLANGC_EXECUTABLE}
      ${SHADER_SOURCE}
      -target spirv -profile spirv_1_4 -emit-spirv-directly
      -fvk-use-entrypoint-name
      -entry vertMain -entry fragMain
      -o ${SHADER_OUTPUT}
    DEPENDS ${SHADER_SOURCE}
    COMMENT "Compiling Shaders/basic.slang"
    VERBATIM
  )
  add_custom_target(vk_video_shaders ALL DEPENDS ${SHADER_OUTPUT})
  add_dependencies(app vk_video_shaders)
  target_compile_definitions(app PRIVATE
    VK_VIDEO_SHADER_DIR="${CMAKE_CURRENT_BINARY_DIR}/shader")
else()
  message(WARNING
    "slangc not found; shaders will not be compiled. "
    "Install Slang or pass -DSLANGC_EXECUTABLE=/path/to/slangc")
endif()
