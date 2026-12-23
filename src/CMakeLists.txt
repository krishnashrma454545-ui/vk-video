file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
  "*.cpp"
)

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
