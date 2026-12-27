cmake_minimum_required(VERSION 3.22.1)
project(FEXCoreAndroidSuperbuild LANGUAGES C CXX ASM)

if(NOT ANDROID)
    message(FATAL_ERROR "This superbuild must use the Android NDK toolchain.")
endif()
if(NOT ANDROID_ABI STREQUAL "arm64-v8a")
    message(FATAL_ERROR "Only arm64-v8a is configured for this build.")
endif()

set(FEX_SOURCE_DIR "" CACHE PATH "Pinned FEX source checkout")
if(NOT EXISTS "${FEX_SOURCE_DIR}/FEXCore/CMakeLists.txt")
    message(FATAL_ERROR "FEX_SOURCE_DIR does not point to the pinned FEX checkout.")
endif()

# FEXCore has a standalone subproject, but the full FEX frontend rejects
# Android. Recreate only the dependency graph needed by FEXCore.
set(ARCHITECTURE_arm64 1)
set(ARCHITECTURE_x86_64 0)
set(MINGW FALSE)
set(BUILD_STEAM_SUPPORT FALSE)
set(BUILD_TESTING FALSE CACHE BOOL "" FORCE)
set(ENABLE_FEX_ALLOCATOR FALSE CACHE BOOL "" FORCE)
set(ENABLE_JEMALLOC_GLIBC_ALLOC FALSE CACHE BOOL "" FORCE)
set(ENABLE_GLIBC_ALLOCATOR_HOOK_FAULT FALSE CACHE BOOL "" FORCE)
set(ENABLE_FEXCORE_PROFILER FALSE CACHE BOOL "" FORCE)
set(ENABLE_VIXL_SIMULATOR FALSE CACHE BOOL "" FORCE)
set(ENABLE_VIXL_DISASSEMBLER FALSE CACHE BOOL "" FORCE)
set(ENABLE_ZYDIS FALSE CACHE BOOL "" FORCE)
set(ENABLE_OFFLINE_TELEMETRY FALSE CACHE BOOL "" FORCE)
set(ENABLE_CCACHE FALSE CACHE BOOL "" FORCE)
set(ENABLE_ASSERTIONS FALSE CACHE BOOL "" FORCE)
set(ENABLE_LTO FALSE CACHE BOOL "" FORCE)
set(FEX_TUNE_COMPILE_FLAGS "")
set(GIT_DESCRIBE_STRING "android-arm64")
set(GIT_HASH "7a1cbc1257ac92980b51d440840c9d8eaf8575c3")
set(GIT_HASH_ARRAY "0x7a, 0x1c, 0xbc, 0x12, 0x57, 0xac, 0x92, 0x98, 0x0b, 0x51, 0xd4, 0x40, 0x84, 0x0c, 0x9d, 0x8e, 0xaf, 0x85, 0x75, 0xc3")

add_compile_definitions(ARCHITECTURE_arm64=1 _LARGEFILE64_SOURCE FEX_DISABLE_TELEMETRY=1)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated/Config")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/include")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

include(CheckCXXCompilerFlag)
include(CheckCXXSourceCompiles)
include(GNUInstallDirs)
find_package(Threads REQUIRED)

function(LinkerGC target)
    if(CMAKE_BUILD_TYPE MATCHES "RELEASE")
        target_link_options(${target} PRIVATE
            "LINKER:--gc-sections"
            "LINKER:--as-needed")
    endif()
endfunction()

# Upstream third-party targets required by FEXCore/Source/CMakeLists.txt.
set(FMT_INSTALL OFF CACHE BOOL "" FORCE)
set(XXHASH_BUILD_XXHSUM OFF CACHE BOOL "" FORCE)
set(XXHASH_BUNDLED_MODE TRUE CACHE BOOL "" FORCE)

add_subdirectory("${FEX_SOURCE_DIR}/External/unordered_dense"
                 "${CMAKE_BINARY_DIR}/deps/unordered_dense")
add_subdirectory("${FEX_SOURCE_DIR}/External/xxhash/cmake_unofficial"
                 "${CMAKE_BINARY_DIR}/deps/xxhash")
add_subdirectory("${FEX_SOURCE_DIR}/External/fmt"
                 "${CMAKE_BINARY_DIR}/deps/fmt")
add_subdirectory("${FEX_SOURCE_DIR}/External/SoftFloat-3e"
                 "${CMAKE_BINARY_DIR}/deps/softfloat")
add_subdirectory("${FEX_SOURCE_DIR}/External/cephes"
                 "${CMAKE_BINARY_DIR}/deps/cephes")
add_subdirectory("${FEX_SOURCE_DIR}/FEXHeaderUtils"
                 "${CMAKE_BINARY_DIR}/deps/header-utils")
add_subdirectory("${FEX_SOURCE_DIR}/CodeEmitter"
                 "${CMAKE_BINARY_DIR}/deps/code-emitter")

add_subdirectory("${FEX_SOURCE_DIR}/FEXCore"
                 "${CMAKE_BINARY_DIR}/fexcore")

if(NOT TARGET FEXCore_shared)
    message(FATAL_ERROR "Upstream FEXCore_shared target was not created.")
endif()

# The standalone FEXCore subproject's allocator helper does not inherit the
# same include setup as the core object targets. Make all source/generated
# include roots explicit for every library target.
foreach(FEX_TARGET FEXCore_Base FEXCore_object FEXCore_shared JemallocLibs)
    if(TARGET ${FEX_TARGET})
        target_include_directories(${FEX_TARGET} PUBLIC
            "${FEX_SOURCE_DIR}/FEXCore/include"
            "${FEX_SOURCE_DIR}/FEXCore/Source"
            "${CMAKE_BINARY_DIR}/include"
            "${CMAKE_BINARY_DIR}/generated")
    endif()
endforeach()

# FEXCore's ARM64 CRC32 helper uses ACLE intrinsics (__crc32{b,h,w,d}).
# Enable the optional ARMv8 CRC extension for the core object sources that
# include this helper. This is a compile-time target feature, not a libc++ flag.
include(CheckCXXCompilerFlag)
check_cxx_compiler_flag("-march=armv8-a+crc" FEX_HAS_ARM64_CRC_FLAG)
if(NOT FEX_HAS_ARM64_CRC_FLAG)
    message(FATAL_ERROR "The Android ARM64 compiler does not support -march=armv8-a+crc.")
endif()
target_compile_options(FEXCore_object PRIVATE -march=armv8-a+crc)

# The upstream object target references these support libraries. Link them
# explicitly into the shared object so it is self-contained at dlopen time.
target_link_libraries(FEXCore_shared PRIVATE
    FEXCore_Base
    Threads::Threads
    ${CMAKE_DL_LIBS})
target_link_options(FEXCore_shared PRIVATE "LINKER:--no-undefined")

set_target_properties(FEXCore_shared PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/artifacts"
    OUTPUT_NAME FEXCore
    BUILD_RPATH ""
    INSTALL_RPATH "")

message(STATUS "FEXCore Android ABI: ${ANDROID_ABI}")
message(STATUS "FEXCore source: ${FEX_SOURCE_DIR}")
message(STATUS "Generated public headers: ${CMAKE_BINARY_DIR}/include")
