plugins { id("com.android.application") }
android {
 namespace = "com.davi.fexemu"
 compileSdk = 36
 ndkVersion = "29.0.14206865"
 defaultConfig {
  applicationId = "com.davi.fexemu"
  minSdk = 26
  targetSdk = 36
  versionCode = 2
  versionName = "2.0.0-alpha"
  ndk { abiFilters += "arm64-v8a" }
  externalNativeBuild {
   cmake {
    cppFlags += "-std=c++20"
    arguments += "-DANDROID_STL=c++_shared"
    arguments += "-DFEXCORE_GENERATED_INCLUDE=${rootProject.projectDir}/build/fexcore-android/include"
    arguments += "-DFEXCORE_GENERATED_CONFIG_INCLUDE=${rootProject.projectDir}/build/fexcore-android/generated"
   }
  }
 }
 externalNativeBuild { cmake { path = file("src/main/cpp/CMakeLists.txt"); version = "3.22.1" } }
}
