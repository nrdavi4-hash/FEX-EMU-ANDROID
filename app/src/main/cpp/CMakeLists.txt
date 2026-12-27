cmake_minimum_required(VERSION 3.22.1)
project(fexemu LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_library(fexemu SHARED
 native-lib.cpp
 ../../../../../native/box64/Box64Manager.cpp
 ../../../../../native/cpu/CpuDispatcher.cpp
 ../../../../../native/system/LinuxSyscalls.cpp
 ../../../../../native/memory/MemoryManager.cpp
 ../../../../../native/graphics/VulkanRenderer.cpp
 ../../../../../native/fex/FexManager.cpp)
target_include_directories(fexemu PRIVATE
 ../../../../../native/box64 ../../../../../native/cpu ../../../../../native/system
 ../../../../../native/memory ../../../../../native/graphics ../../../../../native/fex)
find_library(log-lib log)
find_library(vulkan-lib vulkan)
target_link_libraries(fexemu PRIVATE ${log-lib} ${vulkan-lib})
