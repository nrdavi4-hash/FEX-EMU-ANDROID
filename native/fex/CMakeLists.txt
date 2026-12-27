# Optional FEXCore runtime integration.
# The Android workflow builds this library from the pinned upstream source.
if(NOT ANDROID)
    message(STATUS "FEXCore Android bridge: skipped outside Android")
    return()
endif()

set(FEXCORE_SOURCE_DIR
    "${FEXEMU_ROOT}/native/third_party/FEX/FEXCore"
    CACHE PATH "Pinned upstream FEXCore source directory")

# FEXCore public headers include fmt headers from the pinned External/fmt
# submodule. The Android workflow initializes this dependency explicitly.
set(FEXCORE_FMT_INCLUDE
    "${FEXEMU_ROOT}/native/third_party/FEX/External/fmt/include")
if(NOT EXISTS "${FEXCORE_FMT_INCLUDE}/fmt/format.h")
    message(FATAL_ERROR
        "FEXCore fmt headers are missing. Initialize the pinned FEX External/fmt submodule.")
endif()

set(FEXCORE_UNORDERED_DENSE_INCLUDE
    "${FEXEMU_ROOT}/native/third_party/FEX/External/unordered_dense/include")
if(NOT EXISTS "${FEXCORE_UNORDERED_DENSE_INCLUDE}/ankerl/unordered_dense.h")
    message(FATAL_ERROR
        "FEXCore unordered_dense headers are missing. Initialize the pinned FEX External/unordered_dense submodule.")
endif()
set(FEXCORE_LIBRARY
    "${FEXEMU_ROOT}/app/src/main/jniLibs/${ANDROID_ABI}/libFEXCore.so"
    CACHE FILEPATH "Prebuilt FEXCore shared library for this Android ABI")
set(FEXCORE_GENERATED_INCLUDE
    "${FEXEMU_ROOT}/build/fexcore-android/include"
    CACHE PATH "Generated public headers from the matching FEXCore build")
set(FEXCORE_GENERATED_CONFIG_INCLUDE
    "${FEXEMU_ROOT}/build/fexcore-android/generated"
    CACHE PATH "Generated FEXCore build configuration headers")

if(NOT EXISTS "${FEXCORE_SOURCE_DIR}/include/FEXCore/Core/Context.h")
    message(STATUS "FEXCore source headers unavailable; runtime wrapper is not compiled")
    return()
endif()
if(NOT EXISTS "${FEXCORE_LIBRARY}")
    message(STATUS "libFEXCore.so missing for ${ANDROID_ABI}; runtime wrapper is not compiled")
    return()
endif()
if(NOT EXISTS "${FEXCORE_GENERATED_INCLUDE}/FEXCore/IR/IRDefines.inc")
    message(FATAL_ERROR
        "FEXCore generated IR headers are missing. Build the pinned FEXCore "
        "superbuild before configuring the APK.")
endif()
if(NOT EXISTS "${FEXCORE_GENERATED_INCLUDE}/FEXCore/Config/ConfigValues.inl"
   OR NOT EXISTS "${FEXCORE_GENERATED_INCLUDE}/FEXCore/Config/ConfigOptions.inl"
   OR NOT EXISTS "${FEXCORE_GENERATED_CONFIG_INCLUDE}/git_version.h")
    message(FATAL_ERROR
        "FEXCore generated configuration headers are missing or incomplete.")
endif()

add_library(FEXCore_prebuilt SHARED IMPORTED GLOBAL)
set_target_properties(FEXCore_prebuilt PROPERTIES
    IMPORTED_LOCATION "${FEXCORE_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES
        "${FEXCORE_SOURCE_DIR}/include;${FEXCORE_GENERATED_INCLUDE};${FEXCORE_GENERATED_CONFIG_INCLUDE}")

add_library(fexcore_runtime STATIC Fex.cpp FexPlatform.cpp)
target_include_directories(fexcore_runtime PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${FEXCORE_SOURCE_DIR}/include"
    "${FEXCORE_FMT_INCLUDE}"
    "${FEXCORE_UNORDERED_DENSE_INCLUDE}"
    "${FEXCORE_GENERATED_INCLUDE}"
    "${FEXCORE_GENERATED_CONFIG_INCLUDE}")
target_compile_features(fexcore_runtime PUBLIC cxx_std_20)
target_link_libraries(fexcore_runtime PUBLIC FEXCore_prebuilt)
target_compile_definitions(fexcore_runtime PUBLIC FEXCORE_RUNTIME_LINKED=1)

message(STATUS "FEXCore runtime wrapper enabled for ${ANDROID_ABI}")
