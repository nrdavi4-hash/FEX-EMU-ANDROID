# Optional prebuilt FEXCore integration.
# FEXCore is built separately for Android ARM64 and packaged under jniLibs.
# This target deliberately does not pretend to build upstream FEXCore by itself.
if(NOT ANDROID)
    message(STATUS "FEXCore Android bridge: skipped outside Android")
    return()
endif()

set(FEXCORE_PREBUILT "${CMAKE_CURRENT_LIST_DIR}/../../app/src/main/jniLibs/${ANDROID_ABI}/libFEXCore.so")
if(EXISTS "${FEXCORE_PREBUILT}")
    add_library(FEXCore_prebuilt SHARED IMPORTED GLOBAL)
    set_target_properties(FEXCore_prebuilt PROPERTIES IMPORTED_LOCATION "${FEXCORE_PREBUILT}")
    message(STATUS "FEXCore prebuilt found: ${FEXCORE_PREBUILT}")
else()
    message(STATUS "FEXCore not packaged for ${ANDROID_ABI}; experimental interpreter remains available")
endif()
