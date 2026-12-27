plugins {
    id("com.android.application")
}

android {
    namespace = "com.davi.fexemu"
    compileSdk = 36
    buildToolsVersion = "34.0.0"
    ndkVersion = "29.0.14206865"

    defaultConfig {
        applicationId = "com.davi.fexemu"
        minSdk = 26
        targetSdk = 36
        versionCode = 1
        versionName = "0.1.0-bootstrap"

        ndk {
            abiFilters += "arm64-v8a"
        }

        externalNativeBuild {
            cmake {
                cppFlags += "-std=c++20"
                arguments += "-DANDROID_STL=c++_shared"
                arguments += "-DFEXCORE_GENERATED_INCLUDE=${rootProject.projectDir}/build/fexcore-android/include"
                arguments += "-DFEXCORE_GENERATED_CONFIG_INCLUDE=${rootProject.projectDir}/build/fexcore-android/generated"
                arguments += "-I${projectDir}/native/third_party/fmt/include"
            }
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }
}

