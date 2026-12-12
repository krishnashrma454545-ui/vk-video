add_executable(app app.cpp device.cpp device.hpp GraphicPipeline.cpp GraphicPipeline.hpp )

target_compile_definitions(app PRIVATE VULKAN_HPP_NO_STRUCT_CONSTRUCTORS)
target_link_libraries(app PRIVATE Vulkan::Vulkan glfw)
