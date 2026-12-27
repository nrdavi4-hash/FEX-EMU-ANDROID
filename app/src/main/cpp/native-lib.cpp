#include <jni.h>
#include <string>
#include "Box64Manager.h"
#include "VulkanRenderer.h"
#include "OrbisRuntime.h"
#include "GameLauncher.h"
#include "FexManager.h"

extern "C" JNIEXPORT jstring JNICALL
Java_com_davi_fexemu_MainActivity_nativeGetDiagnostics(JNIEnv* env, jclass) {
#ifdef FEXCORE_RUNTIME_LINKED
    const std::string wrapperStatus = "FEXCore C++ wrapper: compilado e linkado ao APK.";
#else
    const std::string wrapperStatus =
        "FEXCore C++ wrapper: aguardando libFEXCore.so e headers gerados da mesma revisão.";
#endif
    std::string status = "ABI: arm64-v8a\n" + wrapperStatus +
        "\nFEXCore: " + FexManager::status() +
        "\nBox64: " + Box64Manager::status() +
        "\nGPU: " + VulkanRenderer::diagnostics() + "\n" + OrbisRuntime::diagnostics();
    return env->NewStringUTF(status.c_str());
}
extern "C" JNIEXPORT jstring JNICALL
Java_com_davi_fexemu_MainActivity_nativeInitializeFexContext(JNIEnv* env, jclass) {
    const bool initialized = FexManager::initializeContext();
    const std::string result = initialized
        ? "FEXCore context inicializado. Execução de código convidado ainda está desativada."
        : FexManager::status();
    return env->NewStringUTF(result.c_str());
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_davi_fexemu_MainActivity_nativeGetOrbisStatus(JNIEnv* env, jclass) {
    const std::string status = OrbisRuntime::diagnostics();
    return env->NewStringUTF(status.c_str());
}
extern "C" JNIEXPORT jstring JNICALL
Java_com_davi_fexemu_MainActivity_nativeInspectOrbisFd(JNIEnv* env, jclass, jint fd) {
    const std::string result = OrbisRuntime::inspectExecutableFd(static_cast<int>(fd));
    return env->NewStringUTF(result.c_str());
}
extern "C" JNIEXPORT jstring JNICALL
Java_com_davi_fexemu_Box64Bridge_getRuntimeStatus(JNIEnv* env, jclass) {
    const std::string status = Box64Manager::status();
    return env->NewStringUTF(status.c_str());
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_davi_fexemu_MainActivity_nativeLaunchGameFd(JNIEnv* env, jclass, jint fd) {
    const std::string result = GameLauncher::prepareFileDescriptor(static_cast<int>(fd));
    return env->NewStringUTF(result.c_str());
}
