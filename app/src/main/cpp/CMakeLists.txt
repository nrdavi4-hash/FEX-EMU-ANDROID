cmake_minimum_required(VERSION 3.22.1)
project(fexemu LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

get_filename_component(FEXEMU_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../.." ABSOLUTE)

set(FEXEMU_NATIVE_SOURCES
    "${FEXEMU_ROOT}/native/box64/Box64Manager.cpp"
    "${FEXEMU_ROOT}/native/cpu/CpuDispatcher.cpp"
    "${FEXEMU_ROOT}/native/cpu/X64Interpreter.cpp"
    "${FEXEMU_ROOT}/native/cpu/X64Flags.cpp"
    "${FEXEMU_ROOT}/native/system/LinuxSyscalls.cpp"
    "${FEXEMU_ROOT}/native/memory/MemoryManager.cpp"
    "${FEXEMU_ROOT}/native/memory/GuestMemory.cpp"
    "${FEXEMU_ROOT}/native/graphics/VulkanRenderer.cpp"
    "${FEXEMU_ROOT}/native/graphics/VulkanHostBufferPool.cpp"
    "${FEXEMU_ROOT}/native/fex/FexManager.cpp"
    "${FEXEMU_ROOT}/native/fex/FexGuestMemory.cpp"
    "${FEXEMU_ROOT}/native/fex/FexThread.cpp"
    "${FEXEMU_ROOT}/native/orbis/OrbisRuntime.cpp"
    "${FEXEMU_ROOT}/native/orbis/OrbisProcessManager.cpp"
    "${FEXEMU_ROOT}/native/orbis/OrbisElfLoader.cpp"
    "${FEXEMU_ROOT}/native/orbis/OrbisModuleLinker.cpp"
    "${FEXEMU_ROOT}/native/orbis/OrbisElfRelocator.cpp"
    "${FEXEMU_ROOT}/native/orbis/OrbisHle.cpp"
    "${FEXEMU_ROOT}/native/launcher/GameLauncher.cpp"
)

add_library(fexemu SHARED native-lib.cpp ${FEXEMU_NATIVE_SOURCES})

target_include_directories(fexemu PRIVATE
    "${FEXEMU_ROOT}/native/box64"
    "${FEXEMU_ROOT}/native/cpu"
    "${FEXEMU_ROOT}/native/system"
    "${FEXEMU_ROOT}/native/memory"
    "${FEXEMU_ROOT}/native/graphics"
    "${FEXEMU_ROOT}/native/fex"
    "${FEXEMU_ROOT}/native/orbis"
    "${FEXEMU_ROOT}/native/launcher"
    "${FEXEMU_ROOT}/native/third_party/fmt/include"
)

# The FEXCore wrapper is compiled and linked only when the matching Android
# shared library and generated headers are supplied. No stub is presented as
# an executable FEX backend.
add_subdirectory("${FEXEMU_ROOT}/native/fex" "${CMAKE_CURRENT_BINARY_DIR}/fexcore-bridge")
if(TARGET fexcore_runtime)
    target_link_libraries(fexemu PRIVATE fexcore_runtime)
    target_compile_definitions(fexemu PRIVATE FEXCORE_RUNTIME_LINKED=1)
endif()

find_library(log-lib log REQUIRED)
find_library(vulkan-lib vulkan REQUIRED)
find_library(dl-lib dl REQUIRED)
target_link_libraries(fexemu PRIVATE ${log-lib} ${vulkan-lib} ${dl-lib})
