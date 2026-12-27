plugins { id("com.android.application") }
android {
 namespace = "com.davi.fexemu"
 compileSdk = 36
 defaultConfig {
  applicationId = "com.davi.fexemu"
  minSdk = 26
  targetSdk = 36
  versionCode = 1
  versionName = "0.1.0-bootstrap"
  ndk { abiFilters += "arm64-v8a" }
  externalNativeBuild { cmake { cppFlags += "-std=c++20"; arguments += "-DANDROID_STL=c++_shared" } }
 }
 externalNativeBuild { cmake { path = file("src/main/cpp/CMakeLists.txt"); version = "3.22.1" } }
}
