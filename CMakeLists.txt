cmake_minimum_required(VERSION 3.10.0)
project(main VERSION 0.1.0)

find_package(Vulkan REQUIRED COMPONENTS volk shaderc_combined)
find_program(GLSLC glslc REQUIRED)

if(WIN32)
    set(VOLK_STATIC_DEFINES  VK_USE_PLATFORM_WIN32_KHR)
endif()

add_subdirectory(lib/glfw)
add_subdirectory(lib/glm)
add_subdirectory(lib/volk)
add_subdirectory(lib/VulkanMemoryAllocator)


add_executable(${PROJECT_NAME} 
    src/main.cpp
    src/core/vulk-debug.cpp
)

target_link_libraries(${PROJECT_NAME}
    glfw
    glm
    volk
    GPUOpen::VulkanMemoryAllocator
)