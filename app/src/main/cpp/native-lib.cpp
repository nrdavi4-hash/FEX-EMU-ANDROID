#include <jni.h>
#include <string>
#include "Box64Manager.h"
#include "VulkanRenderer.h"
extern "C" JNIEXPORT jstring JNICALL Java_com_davi_fexemu_MainActivity_nativeGetDiagnostics(JNIEnv* e,jclass) {
 std::string s="ABI: arm64-v8a\nBox64: "+Box64Manager::status()+"\nGPU: "+VulkanRenderer::diagnostics();
 return e->NewStringUTF(s.c_str());
}
extern "C" JNIEXPORT jstring JNICALL Java_com_davi_fexemu_Box64Bridge_getRuntimeStatus(JNIEnv* e,jclass) {
 return e->NewStringUTF(Box64Manager::status().c_str());
}
